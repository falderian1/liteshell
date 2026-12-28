// liteshell — minimal Plasma 6 panel replacement for KWin Wayland.
//
// Deliberately boring: signal-driven task list (no polling), no live
// window thumbnails, no hover previews, no per-desktop containment
// reloads. Those are the suspected sources of the 1-5s stalls stock
// plasmashell shows on Meta+1..9 task switches.
//
// Window enumeration talks to KWin's org_kde_plasma_window_management
// Wayland protocol directly (same protocol Plasma's libtaskmanager
// uses), since KF6 KWindowSystem no longer lists foreign windows.

#include <KGlobalAccel>

#include <QAction>
#include <QAbstractListModel>
#include <QColor>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QIcon>
#include <QKeySequence>
#include <QLockFile>
#include <QPixmap>
#include <QProcess>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickImageProvider>
#include <QQuickItem>
#include <QQuickView>
#include <QScreen>
#include <QRegularExpression>
#include <QSettings>
#include <QSet>
#include <QSocketNotifier>
#include <QStandardPaths>
#include <QTimer>

#include <LayerShellQt/Window>

#include <wayland-client.h>
#include "plasma-window-management-client-protocol.h"

#include <algorithm>
#include <cstring>
#include <initializer_list>
#include <utility>

// ---------------------------------------------------------------- tasks

class TaskModel : public QAbstractListModel
{
    Q_OBJECT
public:
    enum Role {
        TitleRole = Qt::UserRole + 1,
        AppIdRole,
        IconRole,
        ActiveRole,
        MinimizedRole,
    };

    explicit TaskModel(QObject *parent = nullptr)
        : QAbstractListModel(parent)
    {
    }

    int rowCount(const QModelIndex & = {}) const override { return m_tasks.size(); }

    QVariant data(const QModelIndex &index, int role) const override
    {
        if (!index.isValid() || index.row() < 0 || index.row() >= m_tasks.size())
            return {};
        const Task &t = m_tasks[index.row()];
        switch (role) {
        case TitleRole: return t.title;
        case AppIdRole: return t.appId;
        case IconRole: return t.icon;
        case ActiveRole: return t.active;
        case MinimizedRole: return t.minimized;
        default: return {};
        }
    }

    QHash<int, QByteArray> roleNames() const override
    {
        return {
            {TitleRole, "title"},
            {AppIdRole, "appId"},
            {IconRole, "iconName"},
            {ActiveRole, "active"},
            {MinimizedRole, "minimized"},
        };
    }

    // Called by the Wayland protocol layer. `window` is the opaque
    // org_kde_plasma_window proxy pointer.
    void upsert(void *window, const QString &title, const QString &appId,
                const QString &icon, bool active, bool minimized)
    {
        const int row = rowOf(window);
        if (row < 0) {
            beginInsertRows({}, m_tasks.size(), m_tasks.size());
            m_tasks.append({window, title, appId, icon, active, minimized});
            endInsertRows();
            return;
        }
        Task &t = m_tasks[row];
        const bool changed = t.title != title || t.appId != appId || t.icon != icon
            || t.active != active || t.minimized != minimized;
        if (!changed)
            return;
        t.title = title;
        t.appId = appId;
        t.icon = icon;
        t.active = active;
        t.minimized = minimized;
        const QModelIndex idx = index(row);
        emit dataChanged(idx, idx, {TitleRole, AppIdRole, IconRole, ActiveRole, MinimizedRole});
    }

    void remove(void *window)
    {
        const int row = rowOf(window);
        if (row < 0)
            return;
        beginRemoveRows({}, row, row);
        m_tasks.removeAt(row);
        endRemoveRows();
    }

    int rowOf(void *window) const
    {
        for (int i = 0; i < m_tasks.size(); ++i) {
            if (m_tasks[i].window == window)
                return i;
        }
        return -1;
    }

    Q_INVOKABLE void activate(int row)
    {
        if (row >= 0 && row < m_tasks.size())
            Q_EMIT activationRequested(m_tasks[row].window);
    }

    // Meta+1..9 entry point, numbering follows visible bar order.
    void activateByNumber(int number)
    {
        const int row = number - 1;
        if (row < 0 || row >= m_tasks.size())
            return;
        Q_EMIT activationRequested(m_tasks[row].window);
    }

Q_SIGNALS:
    void activationRequested(void *window);

private:
    struct Task {
        void *window = nullptr;
        QString title;
        QString appId;
        QString icon;
        bool active = false;
        bool minimized = false;
    };

    QList<Task> m_tasks;
};

// ----------------------------------------------------- wayland protocol

class PlasmaWindowClient : public QObject
{
    Q_OBJECT
public:
    explicit PlasmaWindowClient(TaskModel *model, QObject *parent = nullptr)
        : QObject(parent)
        , m_model(model)
    {
        m_display = wl_display_connect(nullptr);
        if (!m_display) {
            qWarning() << "liteshell: cannot connect to Wayland display; task list disabled";
            return;
        }

        m_registry = wl_display_get_registry(m_display);
        wl_registry_add_listener(m_registry, registryListener(), this);

        // First roundtrip gets the globals and binds the management interface.
        if (wl_display_roundtrip(m_display) < 0) {
            qWarning() << "liteshell: Wayland connection failed; task list disabled";
            wl_display_disconnect(m_display);
            m_display = nullptr;
            return;
        }
        if (!m_management) {
            qWarning() << "liteshell: org_kde_plasma_window_management not available"
                       << "(is another shell like plasmashell still running?)";
            wl_display_disconnect(m_display);
            m_display = nullptr;
            return;
        }
        // Second roundtrip receives initial window events KWin sends on bind.
        if (wl_display_roundtrip(m_display) < 0) {
            qWarning() << "liteshell: Wayland connection failed; task list disabled";
            wl_display_disconnect(m_display);
            m_display = nullptr;
            return;
        }

        m_notifier = new QSocketNotifier(wl_display_get_fd(m_display),
                                         QSocketNotifier::Read, this);
        connect(m_notifier, &QSocketNotifier::activated,
                this, &PlasmaWindowClient::processEvents);
    }

    ~PlasmaWindowClient() override
    {
        if (m_display)
            wl_display_disconnect(m_display);
    }

private:
    struct WindowState {
        org_kde_plasma_window *proxy = nullptr;
        QString title;
        QString appId;
        QString icon;
        uint32_t state = 0;
        bool announced = false; // initial_state received
        bool listed = false;    // currently visible in the task model
    };

    static constexpr uint32_t kStateActive = 0x1;
    static constexpr uint32_t kStateMinimized = 0x2;
    static constexpr uint32_t kStateSkipTaskbar = 0x1000;

    static void onGlobal(void *data, wl_registry *registry, uint32_t name,
                         const char *interface, uint32_t version)
    {
        auto *self = static_cast<PlasmaWindowClient *>(data);
        if (std::strcmp(interface, org_kde_plasma_window_management_interface.name) != 0
            || self->m_management)
            return;
        // The protocol XML requires binding at least v17. v17 has
        // window_with_uuid/get_window_by_uuid (since 12/13), which is all
        // we need; newer versions only add features we ignore.
        if (version < 17) {
            qWarning() << "liteshell: plasma window management v" << version
                       << "is too old (need >= 17)";
            return;
        }
        constexpr uint32_t kBindVersion = 17;
        self->m_management = static_cast<org_kde_plasma_window_management *>(
            wl_registry_bind(registry, name, &org_kde_plasma_window_management_interface,
                             kBindVersion));
        org_kde_plasma_window_management_add_listener(
            self->m_management, managementListener(), self);
    }

    static void onGlobalRemove(void *, wl_registry *, uint32_t) {}

    static const wl_registry_listener *registryListener()
    {
        static const wl_registry_listener listener = {onGlobal, onGlobalRemove};
        return &listener;
    }

    static void onWindowWithUuid(void *data,
                                 org_kde_plasma_window_management *management,
                                 uint32_t id, const char *uuid)
    {
        Q_UNUSED(id)
        auto *self = static_cast<PlasmaWindowClient *>(data);
        if (self->m_windows.contains(uuid))
            return;

        auto *proxy = org_kde_plasma_window_management_get_window_by_uuid(
            management, uuid);
        if (!proxy)
            return;

        auto *ws = new WindowState;
        ws->proxy = proxy;
        self->m_windows.insert(QString::fromUtf8(uuid), ws);
        org_kde_plasma_window_add_listener(proxy, windowListener(), self);
    }

    static const org_kde_plasma_window_management_listener *managementListener()
    {
        static const org_kde_plasma_window_management_listener listener = [] {
            org_kde_plasma_window_management_listener l{};
            l.window_with_uuid = onWindowWithUuid;
            return l;
        }();
        return &listener;
    }

    static WindowState *stateFor(void *data, org_kde_plasma_window *proxy)
    {
        auto *self = static_cast<PlasmaWindowClient *>(data);
        for (WindowState *ws : std::as_const(self->m_windows)) {
            if (ws->proxy == proxy)
                return ws;
        }
        return nullptr;
    }

    static void onTitle(void *data, org_kde_plasma_window *proxy, const char *title)
    {
        if (auto *ws = stateFor(data, proxy)) {
            ws->title = QString::fromUtf8(title ? title : "");
            static_cast<PlasmaWindowClient *>(data)->sync(ws);
        }
    }

    static void onAppId(void *data, org_kde_plasma_window *proxy, const char *appId)
    {
        if (auto *ws = stateFor(data, proxy)) {
            ws->appId = QString::fromUtf8(appId ? appId : "");
            if (ws->icon.isEmpty())
                ws->icon = iconForAppId(ws->appId);
            static_cast<PlasmaWindowClient *>(data)->sync(ws);
        }
    }

    static void onState(void *data, org_kde_plasma_window *proxy, uint32_t flags)
    {
        if (auto *ws = stateFor(data, proxy)) {
            ws->state = flags;
            static_cast<PlasmaWindowClient *>(data)->sync(ws);
        }
    }

    static void onIconName(void *data, org_kde_plasma_window *proxy, const char *name)
    {
        if (auto *ws = stateFor(data, proxy)) {
            ws->icon = QString::fromUtf8(name ? name : "");
            if (ws->icon.isEmpty())
                ws->icon = iconForAppId(ws->appId);
            static_cast<PlasmaWindowClient *>(data)->sync(ws);
        }
    }

    static void onUnmapped(void *data, org_kde_plasma_window *proxy)
    {
        auto *self = static_cast<PlasmaWindowClient *>(data);
        for (auto it = self->m_windows.begin(); it != self->m_windows.end(); ++it) {
            if (it.value()->proxy != proxy)
                continue;
            WindowState *ws = it.value();
            if (ws->listed)
                self->m_model->remove(ws->proxy);
            org_kde_plasma_window_destroy(proxy);
            self->m_windows.erase(it);
            delete ws;
            return;
        }
    }

    static void onInitialState(void *data, org_kde_plasma_window *proxy)
    {
        if (auto *ws = stateFor(data, proxy)) {
            ws->announced = true;
            static_cast<PlasmaWindowClient *>(data)->sync(ws);
        }
    }

    static const org_kde_plasma_window_listener *windowListener()
    {
        static const org_kde_plasma_window_listener listener = [] {
            org_kde_plasma_window_listener l{};
            l.title_changed = onTitle;
            l.app_id_changed = onAppId;
            l.state_changed = onState;
            l.themed_icon_name_changed = onIconName;
            l.unmapped = onUnmapped;
            l.initial_state = onInitialState;
            return l;
        }();
        return &listener;
    }

    // Window icons: themed name from KWin, else Icon= from the matching
    // XDG desktop file (app_id usually equals the desktop file basename).
    static QString iconForAppId(const QString &appId)
    {
        if (appId.isEmpty())
            return {};
        const QString path = QStandardPaths::locate(
            QStandardPaths::ApplicationsLocation, appId + QStringLiteral(".desktop"));
        if (path.isEmpty())
            return {};
        QSettings desktop(path, QSettings::IniFormat);
        desktop.beginGroup(QStringLiteral("Desktop Entry"));
        const QString icon = desktop.value(QStringLiteral("Icon")).toString();
        desktop.endGroup();
        return icon;
    }

    void sync(WindowState *ws)
    {
        const bool skip = (ws->state & kStateSkipTaskbar) != 0;
        const bool shouldList = ws->announced && !skip;
        if (shouldList) {
            m_model->upsert(ws->proxy, ws->title, ws->appId, ws->icon,
                            (ws->state & kStateActive) != 0,
                            (ws->state & kStateMinimized) != 0);
            ws->listed = true;
        } else if (ws->listed) {
            m_model->remove(ws->proxy);
            ws->listed = false;
        }
    }

    void processEvents()
    {
        wl_display_dispatch_pending(m_display);
        if (wl_display_prepare_read(m_display) == 0) {
            if (wl_display_flush(m_display) < 0 && errno != EAGAIN) {
                wl_display_cancel_read(m_display);
                return;
            }
            wl_display_read_events(m_display);
        }
        wl_display_dispatch_pending(m_display);
        // Flush requests queued from callbacks (e.g. get_window_by_uuid
        // for a newly mapped window); without this KWin never sees them.
        wl_display_flush(m_display);
    }

public:
    // Called on the task model's activationRequested signal.
    void activate(void *window)
    {
        if (!m_display || !window)
            return;
        org_kde_plasma_window_set_state(
            static_cast<org_kde_plasma_window *>(window), kStateActive, kStateActive);
        wl_display_flush(m_display);
    }

private:
    TaskModel *m_model = nullptr;
    wl_display *m_display = nullptr;
    wl_registry *m_registry = nullptr;
    org_kde_plasma_window_management *m_management = nullptr;
    QSocketNotifier *m_notifier = nullptr;
    QHash<QString, WindowState *> m_windows;
};

// ------------------------------------------------------------- launcher

class LauncherModel : public QAbstractListModel
{
    Q_OBJECT
public:
    enum Role {
        NameRole = Qt::UserRole + 1,
        IconRole,
        CommentRole,
    };

    explicit LauncherModel(QObject *parent = nullptr)
        : QAbstractListModel(parent)
    {
        scan();
    }

    int rowCount(const QModelIndex & = {}) const override { return m_visible.size(); }

    QVariant data(const QModelIndex &index, int role) const override
    {
        if (!index.isValid() || index.row() < 0 || index.row() >= m_visible.size())
            return {};
        const App &app = m_apps[m_visible[index.row()]];
        switch (role) {
        case NameRole: return app.name;
        case IconRole: return app.icon;
        case CommentRole: return app.comment;
        default: return {};
        }
    }

    QHash<int, QByteArray> roleNames() const override
    {
        return {{NameRole, "name"}, {IconRole, "icon"}, {CommentRole, "comment"}};
    }

    Q_INVOKABLE void setFilter(const QString &text)
    {
        const QString needle = text.trimmed().toLower();
        QList<int> next;
        for (int i = 0; i < m_apps.size(); ++i) {
            if (needle.isEmpty() || m_apps[i].name.toLower().contains(needle)
                || m_apps[i].comment.toLower().contains(needle))
                next.append(i);
        }
        if (next == m_visible)
            return;
        beginResetModel();
        m_visible = next;
        endResetModel();
    }

    Q_INVOKABLE bool launch(int row)
    {
        if (row < 0 || row >= m_visible.size())
            return false;
        return launchDesktop(m_apps[m_visible[row]].exec,
                             m_apps[m_visible[row]].terminal);
    }

    static QString stripFieldCodes(QString token)
    {
        token.replace(QLatin1String("%%"), QStringLiteral("\x01"));
        static const QRegularExpression re(QStringLiteral("%[fFuUdDnNickvm]"));
        token.remove(re);
        token.replace(QLatin1Char('\x01'), QLatin1Char('%'));
        return token;
    }

    static bool launchDesktop(const QString &exec, bool terminal)
    {
        QStringList tokens = tokenize(exec);
        QStringList cleaned;
        for (const QString &tok : std::as_const(tokens)) {
            const QString stripped = stripFieldCodes(tok);
            if (!stripped.isEmpty())
                cleaned.append(stripped);
        }
        if (cleaned.isEmpty())
            return false;

        QString program = cleaned.takeFirst();
        if (terminal) {
            const QString term = QStandardPaths::findExecutable(QStringLiteral("konsole"));
            if (!term.isEmpty()) {
                cleaned.prepend(program);
                cleaned.prepend(QStringLiteral("-e"));
                program = term;
            }
        }
        return QProcess::startDetached(program, cleaned);
    }

private:
    struct App {
        QString name;
        QString exec;
        QString icon;
        QString comment;
        bool terminal = false;
    };

    static QStringList tokenize(const QString &exec)
    {
        QStringList out;
        QString cur;
        bool inQuote = false;
        bool escaped = false;
        bool hasToken = false;
        for (const QChar c : exec) {
            if (escaped) {
                cur += c;
                escaped = false;
                hasToken = true;
            } else if (c == QLatin1Char('\\')) {
                escaped = true;
            } else if (c == QLatin1Char('"')) {
                inQuote = !inQuote;
                hasToken = true;
            } else if (!inQuote && c.isSpace()) {
                if (hasToken) {
                    out.append(cur);
                    cur.clear();
                    hasToken = false;
                }
            } else {
                cur += c;
                hasToken = true;
            }
        }
        if (hasToken)
            out.append(cur);
        return out;
    }

    void scan()
    {
        const QStringList dirs = QStandardPaths::locateAll(QStandardPaths::ApplicationsLocation,
                                                           QString(),
                                                           QStandardPaths::LocateDirectory);
        QHash<QString, App> byDesktopId;
        QSet<QString> seen;
        for (const QString &dir : dirs) {
            const QStringList files = QDir(dir).entryList({QStringLiteral("*.desktop")},
                                                          QDir::Files);
            for (const QString &fileName : files) {
                if (seen.contains(fileName))
                    continue; // first XDG dir wins, even if NoDisplay/hidden
                seen.insert(fileName);
                App app;
                if (!readDesktopFile(dir + QLatin1Char('/') + fileName, app))
                    continue;
                byDesktopId.insert(fileName, app);
            }
        }
        m_apps = byDesktopId.values();
        std::sort(m_apps.begin(), m_apps.end(),
                  [](const App &a, const App &b) { return a.name.compare(b.name, Qt::CaseInsensitive) < 0; });
        m_visible.clear();
        for (int i = 0; i < m_apps.size(); ++i)
            m_visible.append(i);
    }

    static bool readDesktopFile(const QString &path, App &app)
    {
        QSettings settings(path, QSettings::IniFormat);
        settings.beginGroup(QStringLiteral("Desktop Entry"));
        if (settings.value(QStringLiteral("NoDisplay"), false).toBool())
            return false;
        if (settings.value(QStringLiteral("Type"), QStringLiteral("Application"))
                != QLatin1String("Application"))
            return false;
        app.name = settings.value(QStringLiteral("Name")).toString();
        app.exec = settings.value(QStringLiteral("Exec")).toString();
        app.icon = settings.value(QStringLiteral("Icon")).toString();
        app.comment = settings.value(QStringLiteral("Comment")).toString();
        app.terminal = settings.value(QStringLiteral("Terminal"), false).toBool();
        settings.endGroup();
        return !app.name.isEmpty() && !app.exec.isEmpty();
    }

    QList<App> m_apps;
    QList<int> m_visible;
};

// -------------------------------------------------------------- icons

class IconProvider : public QQuickImageProvider
{
public:
    explicit IconProvider()
        : QQuickImageProvider(QQuickImageProvider::Pixmap)
    {
    }

    QPixmap requestPixmap(const QString &id, QSize *size, const QSize &requestedSize) override
    {
        const QSize out = requestedSize.isValid() ? requestedSize : QSize(48, 48);
        if (size)
            *size = out;
        QIcon icon = QFileInfo::exists(id) ? QIcon(id)
                                           : QIcon::fromTheme(id);
        QPixmap pm = icon.pixmap(out);
        if (pm.isNull())
            pm = QIcon::fromTheme(QStringLiteral("application-x-executable")).pixmap(out);
        if (pm.isNull()) {
            pm = QPixmap(out);
            pm.fill(Qt::transparent);
        }
        return pm;
    }
};

// ---------------------------------------------------------------- shell

class Shell : public QObject
{
    Q_OBJECT
public:
    explicit Shell(bool headless = false)
        : QObject()
    {
        m_settings = new QSettings(QStringLiteral("liteshell"), QStringLiteral("liteshell"), this);
        m_panelHeight = m_settings->value(QStringLiteral("panelHeight"), 44).toInt();

        m_tasks = new TaskModel(this);
        m_launcher = new LauncherModel(this);
        m_wayland = new PlasmaWindowClient(m_tasks, this);

        connect(m_tasks, &TaskModel::activationRequested,
                m_wayland, &PlasmaWindowClient::activate);

        if (headless)
            return;

        m_engine = new QQmlEngine(this);
        m_engine->rootContext()->setContextProperty(QStringLiteral("taskModel"), m_tasks);
        m_engine->rootContext()->setContextProperty(QStringLiteral("launcherModel"), m_launcher);
        m_engine->rootContext()->setContextProperty(
            QStringLiteral("wallpaperPath"),
            m_settings->value(QStringLiteral("wallpaper"), QString()).toString());
        m_engine->rootContext()->setContextProperty(QStringLiteral("shell"), this);
        m_engine->addImageProvider(QStringLiteral("appicon"), new IconProvider());

        registerShortcuts();

        for (QScreen *screen : QGuiApplication::screens())
            createForScreen(screen);
        if (qGuiApp) {
            connect(qGuiApp, &QGuiApplication::screenAdded, this,
                    [this](QScreen *s) { createForScreen(s); });
            connect(qGuiApp, &QGuiApplication::screenRemoved, this,
                    [this](QScreen *s) { destroyForScreen(s); });
        }
    }

    TaskModel *tasks() const { return m_tasks; }
    LauncherModel *launcher() const { return m_launcher; }

    Q_INVOKABLE void toggleLauncher(const QString &screenName)
    {
        QScreen *screen = screenByName(screenName);
        auto it = m_windows.find(screen);
        if (it == m_windows.end())
            return;
        QQuickView *popup = it.value().launcher;
        if (popup->isVisible())
            hideLauncher(screen);
        else
            showLauncher(screen);
    }

    Q_INVOKABLE void closeLauncher(const QString &screenName)
    {
        hideLauncher(screenByName(screenName));
    }

private:
    struct OutputWindows {
        QQuickView *wallpaper = nullptr;
        QQuickView *panel = nullptr;
        QQuickView *launcher = nullptr;
    };

    bool onWayland() const
    {
        return QGuiApplication::platformName().startsWith(QLatin1String("wayland"));
    }

    QScreen *screenByName(const QString &name) const
    {
        for (QScreen *screen : QGuiApplication::screens()) {
            if (screen->name() == name)
                return screen;
        }
        return QGuiApplication::primaryScreen();
    }

    QQuickView *makeView(QScreen *screen, const char *file)
    {
        auto *view = new QQuickView(m_engine, nullptr);
        view->setScreen(screen);
        view->setResizeMode(QQuickView::SizeRootObjectToView);
        view->setColor(QColorConstants::Transparent);
        view->setSource(QUrl(QStringLiteral("qrc:/qt/qml/LiteShell/qml/") + QLatin1String(file)));
        if (view->status() == QQuickView::Error) {
            for (const QQmlError &e : view->errors())
                qWarning() << "liteshell:" << e.toString();
        }
        return view;
    }

    static LayerShellQt::Window::Anchors anchors(
        std::initializer_list<LayerShellQt::Window::Anchor> list)
    {
        LayerShellQt::Window::Anchors result;
        for (auto anchor : list)
            result |= anchor;
        return result;
    }

    LayerShellQt::Window *attachLayer(QQuickView *view,
                                      LayerShellQt::Window::Layer layer,
                                      LayerShellQt::Window::Anchors anchors,
                                      int exclusiveZone,
                                      LayerShellQt::Window::KeyboardInteractivity keyboard)
    {
        if (!onWayland())
            return nullptr;
        view->setFlags(view->flags() | Qt::FramelessWindowHint);
        auto *shell = LayerShellQt::Window::get(view);
        if (!shell)
            return nullptr;
        shell->setLayer(layer);
        shell->setAnchors(anchors);
        shell->setExclusiveZone(exclusiveZone);
        shell->setKeyboardInteractivity(keyboard);
        return shell;
    }

    void createForScreen(QScreen *screen)
    {
        if (m_windows.contains(screen))
            return;
        const QRect geo = screen->geometry();

        QQuickView *wallpaper = makeView(screen, "Wallpaper.qml");
        wallpaper->resize(geo.size());
        wallpaper->setPosition(geo.topLeft());
        wallpaper->setFlag(Qt::WindowTransparentForInput, true);
        attachLayer(wallpaper, LayerShellQt::Window::LayerBackground,
                    anchors({LayerShellQt::Window::AnchorLeft,
                             LayerShellQt::Window::AnchorRight,
                             LayerShellQt::Window::AnchorTop,
                             LayerShellQt::Window::AnchorBottom}),
                    0, LayerShellQt::Window::KeyboardInteractivityNone);

        QQuickView *panel = makeView(screen, "Panel.qml");
        panel->resize(geo.width(), m_panelHeight);
        panel->setPosition(QPoint(geo.x(), geo.y() + geo.height() - m_panelHeight));
        attachLayer(panel, LayerShellQt::Window::LayerBottom,
                    anchors({LayerShellQt::Window::AnchorLeft,
                             LayerShellQt::Window::AnchorRight,
                             LayerShellQt::Window::AnchorBottom}),
                    m_panelHeight, LayerShellQt::Window::KeyboardInteractivityNone);

        QQuickView *launcher = makeView(screen, "LauncherPopup.qml");
        const int lw = qMin(720, geo.width() - 32);
        launcher->resize(lw, 440);
        launcher->setPosition(QPoint(geo.x() + 8, geo.y() + geo.height() - m_panelHeight - 448));
        if (auto *layer = attachLayer(launcher, LayerShellQt::Window::LayerTop,
                                      anchors({LayerShellQt::Window::AnchorBottom,
                                               LayerShellQt::Window::AnchorLeft}),
                                      0, LayerShellQt::Window::KeyboardInteractivityOnDemand))
            layer->setMargins(QMargins(8, 0, 0, m_panelHeight + 8));

        connect(launcher, &QWindow::activeChanged, this, [this, screen, launcher]() {
            if (launcher->isVisible() && !launcher->isActive())
                hideLauncher(screen);
        });

        m_windows.insert(screen, {wallpaper, panel, launcher});

        wallpaper->show();
        panel->show(); // popup stays hidden until requested
    }

    void destroyForScreen(QScreen *screen)
    {
        auto it = m_windows.find(screen);
        if (it == m_windows.end())
            return;
        delete it.value().launcher;
        delete it.value().panel;
        delete it.value().wallpaper;
        m_windows.erase(it);
    }

    void showLauncher(QScreen *screen)
    {
        auto it = m_windows.find(screen);
        if (it == m_windows.end())
            return;
        m_launcher->setFilter(QString());
        it.value().launcher->show();
        if (QQuickItem *root = it.value().launcher->rootObject())
            QMetaObject::invokeMethod(root, "resetSearch");
        it.value().launcher->requestActivate();
    }

    void hideLauncher(QScreen *screen)
    {
        auto it = m_windows.find(screen);
        if (it == m_windows.end())
            return;
        it.value().launcher->hide();
    }

    void registerShortcuts()
    {
        for (int i = 1; i <= 9; ++i) {
            auto *action = new QAction(
                QStringLiteral("Activate task %1 on bar").arg(i), this);
            action->setObjectName(QStringLiteral("task-%1").arg(i));
            action->setProperty("componentName", QStringLiteral("liteshell"));
            action->setProperty("componentDisplayName", QStringLiteral("LiteShell"));
            KGlobalAccel::setGlobalShortcut(
                action, QKeySequence(QStringLiteral("Meta+%1").arg(i)));
            connect(action, &QAction::triggered, this,
                    [this, i]() { m_tasks->activateByNumber(i); });
        }
    }

    QSettings *m_settings = nullptr;
    QQmlEngine *m_engine = nullptr;
    TaskModel *m_tasks = nullptr;
    LauncherModel *m_launcher = nullptr;
    PlasmaWindowClient *m_wayland = nullptr;
    int m_panelHeight = 44;
    QHash<QScreen *, OutputWindows> m_windows;
};

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("liteshell"));
    app.setApplicationName(QStringLiteral("liteshell"));
    app.setApplicationDisplayName(QStringLiteral("LiteShell"));
    app.setApplicationVersion(QStringLiteral("0.1.0"));

    const QStringList args = QGuiApplication::arguments();
    const bool checkOnly = args.contains(QStringLiteral("--check-models"));

    const QString cacheDir = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    QDir().mkpath(cacheDir);
    QLockFile lock(cacheDir + QStringLiteral("/liteshell.lock"));
    lock.setStaleLockTime(30000);
    if (!lock.tryLock(0)) {
        if (lock.error() == QLockFile::LockFailedError)
            qWarning() << "liteshell: another instance is running, exiting";
        else
            qWarning() << "liteshell: cannot create lock file in" << cacheDir
                       << ":" << lock.error();
        return 1;
    }

    Shell shell(checkOnly);
    if (checkOnly) {
        qInfo() << "tasks:" << shell.tasks()->rowCount() << "apps:" << shell.launcher()->rowCount();
        return 0;
    }

    if (args.contains(QStringLiteral("--smoke-test")))
        QTimer::singleShot(500, &app, &QCoreApplication::quit);

    qInfo() << "liteshell: panel up,"
            << shell.tasks()->rowCount() << "tasks,"
            << shell.launcher()->rowCount() << "apps";
    return app.exec();
}

#include "main.moc"
