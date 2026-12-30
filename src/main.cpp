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
#include <QCursor>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QGuiApplication>
#include <QIcon>
#include <QKeySequence>
#include <QLockFile>
#include <QPointer>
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

#include "clipboard.h"
#include "config.h"
#include "media.h"
#include "notifications.h"
#include "power.h"
#include "systemcontrol.h"
#include "theme.h"
#include "tray.h"
#include "vitals.h"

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
        AttentionRole,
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
        case AttentionRole: return t.attention;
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
            {AttentionRole, "demandsAttention"},
        };
    }

    // Called by the Wayland protocol layer. `window` is the opaque
    // org_kde_plasma_window proxy pointer.
    void upsert(void *window, const QString &title, const QString &appId,
                const QString &icon, bool active, bool minimized, bool attention = false)
    {
        const int row = rowOf(window);
        if (row < 0) {
            beginInsertRows({}, m_tasks.size(), m_tasks.size());
            m_tasks.append({window, title, appId, icon, active, minimized, attention});
            endInsertRows();
            return;
        }
        Task &t = m_tasks[row];
        const bool changed = t.title != title || t.appId != appId || t.icon != icon
            || t.active != active || t.minimized != minimized || t.attention != attention;
        if (!changed)
            return;
        t.title = title;
        t.appId = appId;
        t.icon = icon;
        t.active = active;
        t.minimized = minimized;
        t.attention = attention;
        const QModelIndex idx = index(row);
        emit dataChanged(idx, idx, {TitleRole, AppIdRole, IconRole, ActiveRole, MinimizedRole, AttentionRole});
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

    Q_INVOKABLE void move(int from, int to)
    {
        if (m_tasks.isEmpty())
            return;
        from = qBound(0, from, m_tasks.size() - 1);
        to = qBound(0, to, m_tasks.size() - 1);
        if (from == to)
            return;
        const int dest = to > from ? to + 1 : to;
        beginMoveRows({}, from, from, {}, dest);
        m_tasks.move(from, to);
        endMoveRows();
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
        bool attention = false;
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
    static constexpr uint32_t kStateDemandsAttention = 0x80;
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

    static void onMgmtUint(void *,
                           org_kde_plasma_window_management *,
                           uint32_t)
    {
    }
    static void onMgmtArray(void *,
                            org_kde_plasma_window_management *,
                            wl_array *)
    {
    }
    static void onMgmtStr(void *,
                          org_kde_plasma_window_management *,
                          const char *)
    {
    }
    static void onMgmt2(void *, org_kde_plasma_window_management *)
    {
    }

    static const org_kde_plasma_window_management_listener *managementListener()
    {
        static const org_kde_plasma_window_management_listener listener = [] {
            org_kde_plasma_window_management_listener l{};
            l.show_desktop_changed = onMgmtUint;
            l.window = onMgmtUint;
            l.stacking_order_changed = onMgmtArray;
            l.stacking_order_uuid_changed = onMgmtStr;
            l.window_with_uuid = onWindowWithUuid;
            l.stacking_order_changed_2 = onMgmt2;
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
            qInfo().noquote() << "[task] app_id:" << (ws->appId.isEmpty() ? QStringLiteral("<empty>") : ws->appId);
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
            qInfo().noquote() << "[task] themed icon for" << ws->appId << "->"
                              << (ws->icon.isEmpty() ? QStringLiteral("<empty>") : ws->icon);
            const QString themed = ws->icon;
            if (ws->icon.isEmpty())
                ws->icon = iconForAppId(ws->appId);
            if (!ws->icon.isEmpty() && ws->icon != themed)
                qInfo().noquote() << "[task] using icon for" << ws->appId << "->" << ws->icon;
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

    // Unused events: no-op slots so libwayland never aborts on NULL.
    static void onIgnore2(void *,
                          org_kde_plasma_window *)
    {
    }
    static void onIgnoreStr(void *,
                            org_kde_plasma_window *,
                            const char *)
    {
    }
    static void onIgnoreInt32(void *,
                              org_kde_plasma_window *,
                              int32_t)
    {
    }
    static void onIgnoreParent(void *,
                               org_kde_plasma_window *,
                               org_kde_plasma_window *)
    {
    }
    static void onIgnoreGeometry(void *,
                                 org_kde_plasma_window *,
                                 int32_t,
                                 int32_t,
                                 uint32_t,
                                 uint32_t)
    {
    }
    static void onIgnoreUint32(void *,
                               org_kde_plasma_window *,
                               uint32_t)
    {
    }
    static void onIgnoreAppMenu(void *,
                                org_kde_plasma_window *,
                                const char *,
                                const char *)
    {
    }

    static const org_kde_plasma_window_listener *windowListener()
    {
        static const org_kde_plasma_window_listener listener = [] {
            org_kde_plasma_window_listener l{};
            l.title_changed = onTitle;
            l.app_id_changed = onAppId;
            l.state_changed = onState;
            l.virtual_desktop_changed = onIgnoreInt32;
            l.themed_icon_name_changed = onIconName;
            l.unmapped = onUnmapped;
            l.initial_state = onInitialState;
            l.parent_window = onIgnoreParent;
            l.geometry = onIgnoreGeometry;
            l.icon_changed = onIgnore2;
            l.pid_changed = onIgnoreUint32;
            l.virtual_desktop_entered = onIgnoreStr;
            l.virtual_desktop_left = onIgnoreStr;
            l.application_menu = onIgnoreAppMenu;
            l.activity_entered = onIgnoreStr;
            l.activity_left = onIgnoreStr;
            l.resource_name_changed = onIgnoreStr;
            l.client_geometry = onIgnoreGeometry;
            l.mapped = onIgnore2;
            l.resource_class_changed = onIgnoreStr;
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
        if (path.isEmpty()) {
            qWarning().noquote() << "[task] no desktop file for app_id" << appId;
            return {};
        }
        QSettings desktop(path, QSettings::IniFormat);
        desktop.beginGroup(QStringLiteral("Desktop Entry"));
        const QString icon = desktop.value(QStringLiteral("Icon")).toString();
        desktop.endGroup();
        if (icon.isEmpty())
            qWarning().noquote() << "[task] desktop file" << path << "has no Icon=";
        else
            qInfo().noquote() << "[task] desktop icon for" << appId << "->" << icon
                              << "from" << path;
        return icon;
    }

    void sync(WindowState *ws)
    {
        const bool skip = (ws->state & kStateSkipTaskbar) != 0;
        const bool shouldList = ws->announced && !skip;
        if (shouldList) {
            if (!ws->listed)
                qInfo().noquote() << "[task] listed:" << ws->appId
                                  << "title:" << ws->title
                                  << "icon:" << (ws->icon.isEmpty() ? QStringLiteral("<none>") : ws->icon);
            m_model->upsert(ws->proxy, ws->title, ws->appId, ws->icon,
                            (ws->state & kStateActive) != 0,
                            (ws->state & kStateMinimized) != 0,
                            (ws->state & kStateDemandsAttention) != 0);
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
        QString name = id;
        const int queryPos = name.indexOf(QLatin1Char('?'));
        if (queryPos >= 0)
            name.truncate(queryPos);
        const bool fromFile = QFileInfo::exists(name);
        QIcon icon = fromFile ? QIcon(name) : QIcon::fromTheme(name);
        QPixmap pm = icon.pixmap(out);
        QString source = fromFile ? QStringLiteral("file") : QStringLiteral("theme");
        if (pm.isNull()) {
            source = fromFile ? QStringLiteral("bad-file")
                              : QStringLiteral("fallback:application-x-executable");
            pm = QIcon::fromTheme(QStringLiteral("application-x-executable")).pixmap(out);
        }
        if (pm.isNull()) {
            source = QStringLiteral("MISSING");
            pm = QPixmap(out);
            pm.fill(Qt::transparent);
        }
        const QString themeName = QIcon::themeName();
        const QString signature = name + QLatin1Char('|') + themeName + QLatin1Char('|') + source;
        if (!m_logged.contains(signature)) {
            m_logged.insert(signature);
            if (source == QLatin1String("theme") || source == QLatin1String("file")) {
                qInfo().noquote() << "[icon] resolved" << name << "via" << source
                                  << "theme:" << themeName;
            } else {
                qWarning().noquote() << "[icon] missing" << name << "in theme" << themeName
                                     << "->" << source;
            }
        }
        return pm;
    }

private:
    QSet<QString> m_logged;
};

// ---------------------------------------------------------------- shell

class Shell : public QObject
{
    Q_OBJECT
public:
    explicit Shell(bool headless = false)
        : QObject()
    {
        m_config = new Config(this);
        m_theme = new Theme(this);
        m_tasks = new TaskModel(this);
        m_launcher = new LauncherModel(this);
        m_wayland = new PlasmaWindowClient(m_tasks, this);
        connect(m_tasks, &TaskModel::activationRequested,
                m_wayland, &PlasmaWindowClient::activate);

        if (headless)
            return;

        m_media = new MediaController(this);
        m_vitals = new VitalsController(this);
        m_control = new SystemControl(this);
        m_power = new PowerManager(this);
        m_clipboard = new ClipboardManager(this);
        m_notifications = new NotificationServer(this);
        m_tray = new SystemTray(this);

        m_engine = new QQmlEngine(this);
        applyContext(m_engine->rootContext());
        m_engine->addImageProvider(QStringLiteral("appicon"), new IconProvider());
        m_engine->addImageProvider(QStringLiteral("tray"), new TrayIconProvider(m_tray));

        registerShortcuts();

        for (QScreen *screen : QGuiApplication::screens())
            createForScreen(screen);
        if (qGuiApp) {
            connect(qGuiApp, &QGuiApplication::screenAdded, this,
                    [this](QScreen *s) { createForScreen(s); });
            connect(qGuiApp, &QGuiApplication::screenRemoved, this,
                    [this](QScreen *s) { destroyForScreen(s); });
        }
        m_geometryTimer.setSingleShot(true);
        m_geometryTimer.setInterval(80);
        connect(&m_geometryTimer, &QTimer::timeout, this,
                [this]() { updatePanelGeometry(); });
        connect(m_config, &Config::panelHeightChanged, this,
                [this]() { m_geometryTimer.start(); });
        connect(m_config, &Config::panelPositionChanged, this,
                [this]() { m_geometryTimer.start(); });
        connect(m_notifications, &NotificationServer::toastChanged, this,
                [this]() { updateToastWindows(); });
        connect(m_tray, &SystemTray::menuRequested, this, [this]() {
            QScreen *screen = QGuiApplication::screenAt(QCursor::pos());
            if (!screen)
                screen = QGuiApplication::primaryScreen();
            if (!screen)
                return;
            auto it = m_windows.find(screen);
            if (it == m_windows.end())
                return;
            OutputWindows &windows = it.value();
            QQuickView *menu = windows.traymenu;
            if (!menu)
                menu = createPopupFor(screen, windows, QStringLiteral("traymenu"));
            if (!menu)
                return;
            qInfo().noquote() << "[popup] show traymenu screen:" << screen->name()
                              << "at cursor" << QCursor::pos();
            hideAllPopups(screen, menu);
            QPointer<QQuickView> ptr(menu);
            QTimer::singleShot(0, this, [this, ptr]() {
                if (ptr)
                    showPopupView(ptr);
            });
        });
        connect(m_control, &SystemControl::osdRequested, this,
                [this](const QString &kind, int value, bool muted) {
            showOsd(kind, value, muted);
        });
        m_osdTimer.setSingleShot(true);
        m_osdTimer.setInterval(1400);
        connect(&m_osdTimer, &QTimer::timeout, this, [this]() {
            for (auto it = m_windows.begin(); it != m_windows.end(); ++it) {
                if (it.value().osd)
                    it.value().osd->hide();
            }
        });
        updateToastWindows();
    }

    ~Shell() override
    {
        for (auto it = m_windows.begin(); it != m_windows.end(); ++it)
            deleteWindows(it.value());
        m_windows.clear();
        delete m_engine;
        m_engine = nullptr;
    }

    TaskModel *tasks() const { return m_tasks; }
    LauncherModel *launcher() const { return m_launcher; }

    Q_INVOKABLE void togglePopup(const QString &name, const QString &screenName)
    {
        togglePopupAt(name, screenName, -1, 0);
    }

    // anchorX/anchorWidth: widget global geometry, -1 = default edge.
    Q_INVOKABLE void togglePopupAt(const QString &name,
                                   const QString &screenName,
                                   int anchorX,
                                   int anchorWidth)
    {
        QScreen *screen = screenByName(screenName);
        auto it = m_windows.find(screen);
        if (it == m_windows.end()) {
            qWarning().noquote() << "[popup]" << name << "requested on unknown screen" << screenName;
            return;
        }
        QQuickView *target = popupFor(it.value(), name);
        if (!target)
            target = createPopupFor(screen, it.value(), name);
        if (!target) {
            qWarning().noquote() << "[popup] unknown popup name" << name;
            return;
        }
        if (target->isVisible()) {
            qInfo().noquote() << "[popup] hide" << name << "screen:"
                              << (screen ? screen->name() : screenName);
            hidePopupView(target);
            return;
        }
        qInfo().noquote() << "[popup] show" << name << "screen:"
                          << (screen ? screen->name() : screenName)
                          << (anchorX >= 0 ? QStringLiteral("anchored") : QStringLiteral("edge"));
        hideAllPopups(screen, target);
        if (name == QLatin1String("launcher"))
            m_launcher->setFilter(QString());
        QPointer<QQuickView> ptr(target);
        const QString popupName = name;
        QTimer::singleShot(0, this, [this, ptr, popupName, screen,
                                     anchorX, anchorWidth]() {
            if (!ptr)
                return;
            if (popupName == QLatin1String("launcher")) {
                if (QQuickItem *root = ptr->rootObject())
                    QMetaObject::invokeMethod(root, "resetSearch");
            }
            if (anchorX >= 0 && screen)
                placePopupAt(ptr, screen, anchorX, anchorWidth);
            showPopupView(ptr);
        });
    }

    Q_INVOKABLE void closePopup(const QString &screenName)
    {
        qInfo().noquote() << "[popup] close all on screen" << screenName;
        hideAllPopups(screenByName(screenName), nullptr);
    }

    Q_INVOKABLE void launchKrunner()
    {
        QProcess::startDetached(QStringLiteral("krunner"), {});
    }

private:
    struct OutputWindows {
        QQuickView *wallpaper = nullptr;
        QQuickView *panel = nullptr;
        QQuickView *launcher = nullptr;
        QQuickView *calendar = nullptr;
        QQuickView *vitals = nullptr;
        QQuickView *control = nullptr;
        QQuickView *settings = nullptr;
        QQuickView *clipboard = nullptr;
        QQuickView *notifications = nullptr;
        QQuickView *traymenu = nullptr;
        QQuickView *toast = nullptr;
        QQuickView *osd = nullptr;
    };

    bool onWayland() const
    {
        return QGuiApplication::platformName().startsWith(QLatin1String("wayland"));
    }

    bool panelAtTop() const
    {
        return m_config->panelPosition() == QLatin1String("top");
    }

    QScreen *screenByName(const QString &name) const
    {
        for (QScreen *screen : QGuiApplication::screens()) {
            if (screen->name() == name)
                return screen;
        }
        return QGuiApplication::primaryScreen();
    }

    QQuickView *popupFor(const OutputWindows &windows, const QString &name) const
    {
        if (name == QLatin1String("launcher"))
            return windows.launcher;
        if (name == QLatin1String("calendar"))
            return windows.calendar;
        if (name == QLatin1String("vitals"))
            return windows.vitals;
        if (name == QLatin1String("control"))
            return windows.control;
        if (name == QLatin1String("settings"))
            return windows.settings;
        if (name == QLatin1String("clipboard"))
            return windows.clipboard;
        if (name == QLatin1String("notifications"))
            return windows.notifications;
        if (name == QLatin1String("traymenu"))
            return windows.traymenu;
        return nullptr;
    }

    QQuickView *createPopupFor(QScreen *screen, OutputWindows &windows,
                               const QString &name)
    {
        const QRect geo = screen->geometry();
        QQuickView *view = nullptr;
        if (name == QLatin1String("launcher")) {
            view = makePopup(screen, geo, "LauncherPopup.qml", 720, 440, false);
            windows.launcher = view;
        } else if (name == QLatin1String("calendar")) {
            view = makePopup(screen, geo, "CalendarPopup.qml", 360, 340, true);
            windows.calendar = view;
        } else if (name == QLatin1String("vitals")) {
            view = makePopup(screen, geo, "VitalsPopup.qml", 340, 220, true);
            windows.vitals = view;
        } else if (name == QLatin1String("control")) {
            view = makePopup(screen, geo, "ControlCenterPopup.qml", 380, 700, true);
            windows.control = view;
        } else if (name == QLatin1String("settings")) {
            view = makePopup(screen, geo, "SettingsPopup.qml", 400, 660, true);
            windows.settings = view;
        } else if (name == QLatin1String("clipboard")) {
            view = makePopup(screen, geo, "ClipboardPopup.qml", 420, 460, true);
            windows.clipboard = view;
        } else if (name == QLatin1String("notifications")) {
            view = makePopup(screen, geo, "NotificationsPopup.qml", 420, 560, true);
            windows.notifications = view;
        } else if (name == QLatin1String("traymenu")) {
            view = makePopup(screen, geo, "TrayMenuPopup.qml", 320, 420, true);
            if (view)
                view->setProperty("_liteshellTrayMenu", true);
            windows.traymenu = view;
        }
        if (view)
            qInfo().noquote() << "[popup] created" << name << "on demand for screen"
                              << screen->name();
        return view;
    }

    void applyContext(QQmlContext *ctx)
    {
        if (!ctx)
            return;
        ctx->setContextProperty(QStringLiteral("taskModel"), m_tasks);
        ctx->setContextProperty(QStringLiteral("launcherModel"), m_launcher);
        ctx->setContextProperty(QStringLiteral("appConfig"), m_config);
        ctx->setContextProperty(QStringLiteral("theme"), m_theme);
        ctx->setContextProperty(QStringLiteral("shell"), this);
        ctx->setContextProperty(QStringLiteral("media"), m_media);
        ctx->setContextProperty(QStringLiteral("vitals"), m_vitals);
        ctx->setContextProperty(QStringLiteral("control"), m_control);
        ctx->setContextProperty(QStringLiteral("power"), m_power);
        ctx->setContextProperty(QStringLiteral("clipboard"), m_clipboard);
        ctx->setContextProperty(QStringLiteral("notifications"), m_notifications);
        ctx->setContextProperty(QStringLiteral("tray"), m_tray);
    }

    QQuickView *makeView(QScreen *screen, const char *file)
    {
        auto *view = new QQuickView(m_engine, nullptr);
        applyContext(view->rootContext());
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

    static void setScope(LayerShellQt::Window *shell, const char *scope)
    {
        if (shell)
            shell->setScope(QString::fromLatin1(scope));
    }

    void applyPopupPlacement(QQuickView *view, bool alignRight)
    {
        if (!onWayland() || !view)
            return;
        auto *layer = LayerShellQt::Window::get(view);
        if (!layer)
            return;
        const bool atTop = panelAtTop();
        const int gap = m_config->panelHeight() + 8;
        const auto edge = atTop ? LayerShellQt::Window::AnchorTop
                                : LayerShellQt::Window::AnchorBottom;
        layer->setAnchors(alignRight ? anchors({edge, LayerShellQt::Window::AnchorRight})
                                     : anchors({edge, LayerShellQt::Window::AnchorLeft}));
        if (atTop) {
            layer->setMargins(alignRight ? QMargins(0, gap, 8, 0)
                                         : QMargins(8, gap, 0, 0));
        } else {
            layer->setMargins(alignRight ? QMargins(0, 0, 8, gap)
                                         : QMargins(8, 0, 0, gap));
        }
    }

    void placePopupAt(QQuickView *view, QScreen *screen,
                      int anchorX, int anchorWidth)
    {
        if (!view || !screen)
            return;
        const QRect geo = screen->geometry();
        const int w = view->width();
        const int h = view->height();
        int x = anchorX + anchorWidth / 2 - w / 2;
        const int minX = geo.x() + 8;
        const int maxX = geo.x() + geo.width() - w - 8;
        x = maxX >= minX ? qBound(minX, x, maxX) : minX;
        if (onWayland()) {
            auto *layer = LayerShellQt::Window::get(view);
            if (!layer)
                return;
            const bool atTop = panelAtTop();
            const int gap = m_config->panelHeight() + 8;
            const int right = geo.x() + geo.width() - (x + w);
            const auto edge = atTop ? LayerShellQt::Window::AnchorTop
                                    : LayerShellQt::Window::AnchorBottom;
            layer->setAnchors(anchors({edge, LayerShellQt::Window::AnchorRight}));
            layer->setMargins(atTop ? QMargins(0, gap, right, 0)
                                    : QMargins(0, 0, right, gap));
            layer->setExclusiveZone(0);
        } else {
            const int panelHeight = m_config->panelHeight();
            const bool atTop = panelAtTop();
            const int y = atTop ? geo.y() + panelHeight + 8
                                : geo.y() + geo.height() - panelHeight - 8 - h;
            view->setPosition(QPoint(x, y));
        }
    }

    void applyToastPlacement(QQuickView *view, QScreen *screen)
    {
        if (!view || !screen)
            return;
        const QRect geo = screen->geometry();
        if (onWayland()) {
            if (auto *layer = LayerShellQt::Window::get(view)) {
                layer->setAnchors(anchors({LayerShellQt::Window::AnchorTop,
                                           LayerShellQt::Window::AnchorRight}));
                layer->setMargins(QMargins(0, 12, 12, 0));
                layer->setExclusiveZone(0);
            }
        } else {
            view->setPosition(QPoint(geo.x() + geo.width() - view->width() - 12,
                                     geo.y() + 12));
        }
    }

    void applyOsdPlacement(QQuickView *view, QScreen *screen)
    {
        if (!view || !screen)
            return;
        const QRect geo = screen->geometry();
        const int gap = panelAtTop() ? 56 : m_config->panelHeight() + 36;
        if (onWayland()) {
            if (auto *layer = LayerShellQt::Window::get(view)) {
                layer->setAnchors(anchors({LayerShellQt::Window::AnchorBottom}));
                layer->setMargins(QMargins(0, 0, 0, gap));
                layer->setExclusiveZone(0);
            }
        } else {
            view->setPosition(QPoint(geo.x() + (geo.width() - view->width()) / 2,
                                     geo.y() + geo.height() - gap - view->height()));
        }
    }

    void showOsd(const QString &kind, int value, bool muted)
    {
        QScreen *screen = QGuiApplication::screenAt(QCursor::pos());
        if (!screen)
            screen = QGuiApplication::primaryScreen();
        if (!screen)
            return;
        auto it = m_windows.find(screen);
        if (it == m_windows.end())
            return;
        OutputWindows &windows = it.value();
        if (!windows.osd) {
            QQuickView *osd = makeView(screen, "Osd.qml");
            osd->resize(360, 104);
            osd->setFlag(Qt::WindowTransparentForInput, true);
            attachLayer(osd, LayerShellQt::Window::LayerOverlay,
                        anchors({LayerShellQt::Window::AnchorBottom}),
                        0, LayerShellQt::Window::KeyboardInteractivityNone);
            setScope(LayerShellQt::Window::get(osd), "on-screen-display");
            applyOsdPlacement(osd, screen);
            windows.osd = osd;
        }
        qInfo().noquote() << "[osd] show" << kind << value
                          << (muted ? QStringLiteral("muted") : QString())
                          << "screen:" << screen->name();
        QQuickView *view = windows.osd;
        QQuickItem *root = view->rootObject();
        if (!root)
            return;
        applyOsdPlacement(view, screen);
        root->setProperty("kind", kind);
        root->setProperty("value", value);
        root->setProperty("muted", muted);
        view->show();
        m_osdTimer.start();
    }

    void updatePanelGeometry()
    {
        const int panelHeight = m_config->panelHeight();
        const bool atTop = panelAtTop();
        for (auto it = m_windows.begin(); it != m_windows.end(); ++it) {
            QScreen *screen = it.key();
            OutputWindows &windows = it.value();
            const QRect geo = screen->geometry();
            if (windows.panel) {
                windows.panel->resize(geo.width(), panelHeight);
                windows.panel->setPosition(QPoint(
                    geo.x(), atTop ? geo.y()
                                   : geo.y() + geo.height() - panelHeight));
                if (onWayland()) {
                    if (auto *layer = LayerShellQt::Window::get(windows.panel)) {
                        layer->setAnchors(anchors({
                            LayerShellQt::Window::AnchorLeft,
                            LayerShellQt::Window::AnchorRight,
                            atTop ? LayerShellQt::Window::AnchorTop
                                  : LayerShellQt::Window::AnchorBottom}));
                        layer->setExclusiveZone(panelHeight);
                    }
                }
            }
            auto place = [&](QQuickView *popup, bool alignRight, int width, int height) {
                if (!popup)
                    return;
                const int w = qMin(width, qMax(200, geo.width() - 16));
                const int h = qMin(height, qMax(120, geo.height() - panelHeight - 16));
                popup->resize(w, h);
                const int x = alignRight ? geo.x() + geo.width() - w - 8 : geo.x() + 8;
                const int y = atTop ? geo.y() + panelHeight + 8
                                    : geo.y() + geo.height() - panelHeight - 8 - h;
                popup->setPosition(QPoint(x, y));
                applyPopupPlacement(popup, alignRight);
            };
            place(windows.launcher, false, 720, 440);
            place(windows.calendar, true, 360, 340);
            place(windows.vitals, true, 340, 220);
            place(windows.control, true, 380, 700);
            place(windows.settings, true, 400, 660);
            place(windows.clipboard, true, 420, 460);
            place(windows.notifications, true, 420, 560);
            place(windows.traymenu, true, 320, 420);
            if (windows.toast) {
                windows.toast->setPosition(QPoint(geo.x() + geo.width() - 392,
                                                  geo.y() + 12));
                applyToastPlacement(windows.toast, screen);
            }
            if (windows.osd)
                applyOsdPlacement(windows.osd, screen);
        }
    }

    QQuickView *makePopup(QScreen *screen, const QRect &geo, const char *file,
                          int width, int height, bool alignRight)
    {
        QQuickView *view = makeView(screen, file);
        const int panelHeight = m_config->panelHeight();
        const int w = qMin(width, qMax(200, geo.width() - 16));
        const int h = qMin(height, qMax(120, geo.height() - panelHeight - 16));
        view->resize(w, h);
        const bool atTop = panelAtTop();
        const int x = alignRight ? geo.x() + geo.width() - w - 8 : geo.x() + 8;
        const int y = atTop ? geo.y() + panelHeight + 8
                            : geo.y() + geo.height() - panelHeight - 8 - h;
        view->setPosition(QPoint(x, y));
        const auto edge = atTop ? LayerShellQt::Window::AnchorTop
                                : LayerShellQt::Window::AnchorBottom;
        const auto anchorSet = alignRight
            ? anchors({edge, LayerShellQt::Window::AnchorRight})
            : anchors({edge, LayerShellQt::Window::AnchorLeft});
        attachLayer(view, LayerShellQt::Window::LayerTop, anchorSet, 0,
                    LayerShellQt::Window::KeyboardInteractivityOnDemand);
        setScope(LayerShellQt::Window::get(view), "dialog");
        applyPopupPlacement(view, alignRight);
        connect(view, &QWindow::activeChanged, this, [this, view]() {
            if (view->isActive()) {
                m_popupWasActive.insert(view, true);
                return;
            }
            if (!view->isVisible() || !m_popupWasActive.value(view, false))
                return;
            QPointer<QQuickView> ptr(view);
            QTimer::singleShot(250, this, [this, ptr]() {
                if (!ptr || !ptr->isVisible() || ptr->isActive()
                    || !m_popupWasActive.value(ptr, false))
                    return;
                hidePopupView(ptr);
            });
        });
        return view;
    }

    void createForScreen(QScreen *screen)
    {
        if (m_windows.contains(screen))
            return;
        const QRect geo = screen->geometry();

        QQuickView *wallpaper = makeView(screen, "Wallpaper.qml");
        wallpaper->resize(geo.size());
        wallpaper->setPosition(geo.topLeft());
        if (auto *shell = attachLayer(wallpaper, LayerShellQt::Window::LayerBackground,
                    anchors({LayerShellQt::Window::AnchorLeft,
                             LayerShellQt::Window::AnchorRight,
                             LayerShellQt::Window::AnchorTop,
                             LayerShellQt::Window::AnchorBottom}),
                    0, LayerShellQt::Window::KeyboardInteractivityNone)) {
            shell->setScope(QStringLiteral("desktop"));
            shell->setExclusiveZone(-1);
            qInfo().noquote() << "[wallpaper] layer background desktop scope for screen"
                              << screen->name() << "size" << wallpaper->size();
        } else {
            qWarning().noquote() << "[wallpaper] layer-shell unavailable for screen"
                                 << screen->name();
        }

        const int panelHeight = m_config->panelHeight();
        const bool atTop = panelAtTop();
        QQuickView *panel = makeView(screen, "Panel.qml");
        panel->resize(geo.width(), panelHeight);
        panel->setPosition(QPoint(
            geo.x(), atTop ? geo.y() : geo.y() + geo.height() - panelHeight));
        attachLayer(panel, LayerShellQt::Window::LayerTop,
                    anchors({LayerShellQt::Window::AnchorLeft,
                             LayerShellQt::Window::AnchorRight,
                             atTop ? LayerShellQt::Window::AnchorTop
                                   : LayerShellQt::Window::AnchorBottom}),
                    panelHeight, LayerShellQt::Window::KeyboardInteractivityNone);
        setScope(LayerShellQt::Window::get(panel), "dock");

        OutputWindows windows;
        windows.wallpaper = wallpaper;
        windows.panel = panel;
        m_windows.insert(screen, windows);

        // Popups, toast and OSD are created on demand to keep startup memory low.
        wallpaper->show();
        panel->show();
        updateToastWindows();
    }

    void destroyForScreen(QScreen *screen)
    {
        auto it = m_windows.find(screen);
        if (it == m_windows.end())
            return;
        OutputWindows windows = it.value();
        m_windows.erase(it);
        deleteWindows(windows);
    }

    void deleteWindows(const OutputWindows &windows)
    {
        delete windows.osd;
        delete windows.toast;
        delete windows.traymenu;
        delete windows.notifications;
        delete windows.clipboard;
        delete windows.settings;
        delete windows.control;
        delete windows.vitals;
        delete windows.calendar;
        delete windows.launcher;
        delete windows.panel;
        delete windows.wallpaper;
    }

    void showPopupView(QQuickView *view)
    {
        if (!view)
            return;
        view->show();
        if (QQuickItem *root = view->rootObject())
            QMetaObject::invokeMethod(root, "takeFocus");
        m_popupWasActive.insert(view, false);
        view->requestActivate();
    }

    void hidePopupView(QQuickView *view)
    {
        if (!view)
            return;
        if (view->isVisible())
            view->hide();
        if (view->property("_liteshellTrayMenu").toBool() && m_tray)
            m_tray->closeMenu();
        m_popupWasActive.insert(view, false);
    }

    void hideAllPopups(QScreen *screen, QQuickView *except)
    {
        auto it = m_windows.find(screen);
        if (it == m_windows.end())
            return;
        const OutputWindows &w = it.value();
        QQuickView *views[] = {w.launcher, w.calendar, w.vitals, w.control,
                               w.settings, w.clipboard, w.notifications, w.traymenu};
        for (QQuickView *view : views) {
            if (!view || view == except)
                continue;
            if (view->isVisible())
                hidePopupView(view);
        }
    }

    void updateToastWindows()
    {
        if (!m_notifications)
            return;
        const bool show = m_notifications->hasToast();
        QScreen *primary = QGuiApplication::primaryScreen();
        for (auto it = m_windows.begin(); it != m_windows.end(); ++it) {
            OutputWindows &w = it.value();
            const bool wanted = show && it.key() == primary;
            if (wanted && !w.toast) {
                QScreen *screen = it.key();
                const QRect geo = screen->geometry();
                QQuickView *toast = makeView(screen, "NotificationToast.qml");
                toast->resize(380, 112);
                toast->setPosition(QPoint(geo.x() + geo.width() - 392, geo.y() + 12));
                attachLayer(toast, LayerShellQt::Window::LayerTop,
                            anchors({LayerShellQt::Window::AnchorTop,
                                     LayerShellQt::Window::AnchorRight}),
                            0, LayerShellQt::Window::KeyboardInteractivityNone);
                setScope(LayerShellQt::Window::get(toast), "notification");
                applyToastPlacement(toast, screen);
                w.toast = toast;
            }
            QQuickView *toast = w.toast;
            if (!toast)
                continue;
            if (wanted && !toast->isVisible())
                toast->show();
            else if (!wanted && toast->isVisible())
                toast->hide();
        }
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
        auto *clip = new QAction(QStringLiteral("Toggle clipboard history"), this);
        clip->setObjectName(QStringLiteral("toggle-clipboard"));
        clip->setProperty("componentName", QStringLiteral("liteshell"));
        clip->setProperty("componentDisplayName", QStringLiteral("LiteShell"));
        KGlobalAccel::setGlobalShortcut(clip, QKeySequence(QStringLiteral("Meta+V")));
        connect(clip, &QAction::triggered, this, [this]() {
            QScreen *screen = QGuiApplication::screenAt(QCursor::pos());
            if (!screen)
                screen = QGuiApplication::primaryScreen();
            if (screen)
                togglePopup(QStringLiteral("clipboard"), screen->name());
        });
    }

    Config *m_config = nullptr;
    Theme *m_theme = nullptr;
    QQmlEngine *m_engine = nullptr;
    TaskModel *m_tasks = nullptr;
    LauncherModel *m_launcher = nullptr;
    PlasmaWindowClient *m_wayland = nullptr;
    MediaController *m_media = nullptr;
    VitalsController *m_vitals = nullptr;
    SystemControl *m_control = nullptr;
    PowerManager *m_power = nullptr;
    ClipboardManager *m_clipboard = nullptr;
    NotificationServer *m_notifications = nullptr;
    SystemTray *m_tray = nullptr;
    QHash<QScreen *, OutputWindows> m_windows;
    QHash<QQuickView *, bool> m_popupWasActive;
    QTimer m_geometryTimer;
    QTimer m_osdTimer;
};

int main(int argc, char *argv[])
{
    // Must run before QGuiApplication so Qt Wayland loads the layer-shell
    // shell integration; otherwise every view is a plain xdg toplevel and
    // layer/anchor settings are ignored.
    // LayerShellQt::Window::get(view) enables layer-shell per window on Qt >= 6.5.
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
