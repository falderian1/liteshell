#include "theme.h"

#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QIcon>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>

namespace {

QColor parseColor(const QString &value, const QColor &fallback)
{
    QString s = value.trimmed();
    if (s.isEmpty())
        return fallback;
    if (s.startsWith(QLatin1Char('#'))) {
        const QColor c(s);
        return c.isValid() ? c : fallback;
    }
    const QStringList parts = s.split(QLatin1Char(','), Qt::SkipEmptyParts);
    if (parts.size() >= 3) {
        bool ok = false;
        const int r = parts[0].trimmed().toInt(&ok);
        if (!ok)
            return fallback;
        const int g = parts[1].trimmed().toInt();
        const int b = parts[2].trimmed().toInt();
        const int a = parts.size() >= 4 ? parts[3].trimmed().toInt() : 255;
        return QColor(qBound(0, r, 255), qBound(0, g, 255),
                      qBound(0, b, 255), qBound(0, a, 255));
    }
    const QColor c(s);
    return c.isValid() ? c : fallback;
}

QColor withAlpha(QColor c, int alpha)
{
    c.setAlpha(qBound(0, alpha, 255));
    return c;
}

QStringList iconSearchPaths()
{
    QStringList paths;
    const QString home = QDir::homePath();
    paths << home + QStringLiteral("/.icons")
          << home + QStringLiteral("/.local/share/icons");
    const QStringList dataDirs =
        QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation);
    for (const QString &dir : dataDirs) {
        const QString icons = dir + QStringLiteral("/icons");
        if (!paths.contains(icons))
            paths.append(icons);
    }
    paths << QStringLiteral("/usr/local/share/icons")
          << QStringLiteral("/usr/share/icons");
    paths.removeDuplicates();
    return paths;
}

bool hasIconTheme(const QStringList &searchPaths, const QString &name)
{
    if (name.isEmpty())
        return false;
    for (const QString &dir : searchPaths) {
        if (QFileInfo::exists(dir + QLatin1Char('/') + name
                              + QStringLiteral("/index.theme")))
            return true;
    }
    return false;
}

} // namespace

Theme::Theme(QObject *parent)
    : QObject(parent)
{
    reload();
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    watchFile(dir + QStringLiteral("/kdeglobals"));
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this,
            [this](const QString &path) {
        reload();
        QTimer::singleShot(150, this, [this, path]() {
            if (QFileInfo::exists(path) && !m_watcher.files().contains(path))
                m_watcher.addPath(path);
        });
    });
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this,
            [this](const QString &) {
        const QString dir = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
        const QString path = dir + QStringLiteral("/kdeglobals");
        if (QFileInfo::exists(path) && !m_watcher.files().contains(path))
            m_watcher.addPath(path);
        reload();
    });
    const QString configDir = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    if (QFileInfo::exists(configDir))
        m_watcher.addPath(configDir);
}

void Theme::watchFile(const QString &path)
{
    if (QFileInfo::exists(path) && !m_watcher.files().contains(path))
        m_watcher.addPath(path);
}

void Theme::reload()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    QSettings s(dir + QStringLiteral("/kdeglobals"), QSettings::IniFormat);

    // Defaults: Breeze Dark, close to stock Plasma 6.
    const QColor defWindow(35, 38, 43);
    const QColor defWindowText(239, 240, 241);
    const QColor defInactive(127, 140, 141);
    const QColor defButton(42, 46, 52);
    const QColor defButtonText(239, 240, 241);
    const QColor defView(27, 30, 34);
    const QColor defViewText(252, 252, 252);
    const QColor defHighlight(61, 174, 233);
    const QColor defHighlightedText(255, 255, 255);

    auto read = [&s](const QString &group, const QString &key,
                     const QColor &fallback) -> QColor {
        s.beginGroup(group);
        const QString v = s.value(key).toString();
        s.endGroup();
        return parseColor(v, fallback);
    };

    m_window = read(QStringLiteral("Colors:Window"), QStringLiteral("BackgroundNormal"), defWindow);
    m_windowText = read(QStringLiteral("Colors:Window"), QStringLiteral("ForegroundNormal"), defWindowText);
    m_inactiveText = read(QStringLiteral("Colors:Window"), QStringLiteral("ForegroundInactive"), defInactive);
    m_button = read(QStringLiteral("Colors:Button"), QStringLiteral("BackgroundNormal"), defButton);
    m_buttonText = read(QStringLiteral("Colors:Button"), QStringLiteral("ForegroundNormal"), defButtonText);
    m_view = read(QStringLiteral("Colors:View"), QStringLiteral("BackgroundNormal"), defView);
    m_viewText = read(QStringLiteral("Colors:View"), QStringLiteral("ForegroundNormal"), defViewText);
    m_highlight = read(QStringLiteral("Colors:Selection"), QStringLiteral("BackgroundNormal"), defHighlight);
    m_highlightedText = read(QStringLiteral("Colors:Selection"), QStringLiteral("ForegroundNormal"),
                             defHighlightedText);

    const QColor hover = read(QStringLiteral("Colors:Window"), QStringLiteral("DecorationHover"),
                              withAlpha(m_windowText, 38));
    m_hover = hover;
    if (m_hover.alpha() == 255)
        m_hover.setAlpha(64);
    m_pressed = read(QStringLiteral("Colors:Window"), QStringLiteral("DecorationFocus"),
                     withAlpha(m_highlight, 100));
    m_pressed.setAlpha(qMin(m_pressed.alpha(), 110));
    m_border = withAlpha(m_windowText, 42);
    const QColor windowBorder = read(QStringLiteral("Colors:Window"), QStringLiteral("ForegroundNormal"),
                                     m_windowText);
    if (windowBorder.isValid())
        m_border = withAlpha(windowBorder, 42);
    m_panel = withAlpha(m_window, 235);
    m_proSurface = QColor(qRound(m_window.red() + (m_button.red() - m_window.red()) * 0.18),
                          qRound(m_window.green() + (m_button.green() - m_window.green()) * 0.18),
                          qRound(m_window.blue() + (m_button.blue() - m_window.blue()) * 0.18));

    s.beginGroup(QStringLiteral("Icons"));
    const QString iconTheme = s.value(QStringLiteral("Theme")).toString().trimmed();
    s.endGroup();

    // Honour the Plasma icon theme directly. Plasma leaves [Icons] Theme
    // unset when using the default Breeze icons; in that case follow the
    // colour scheme (Breeze Dark on dark panels, Breeze on light ones).
    const QStringList searchPaths = iconSearchPaths();
    QIcon::setThemeSearchPaths(searchPaths);
    const bool darkWindow =
        (m_window.red() * 299 + m_window.green() * 587 + m_window.blue() * 114)
            / 1000 < 128;
    const QString preferred = darkWindow ? QStringLiteral("breeze-dark")
                                         : QStringLiteral("breeze");
    const QString alternate = darkWindow ? QStringLiteral("breeze")
                                         : QStringLiteral("breeze-dark");
    QString fallback = preferred;
    if (!hasIconTheme(searchPaths, fallback))
        fallback = alternate;
    if (!hasIconTheme(searchPaths, fallback))
        fallback = QStringLiteral("hicolor");
    QString resolved = iconTheme;
    if (!hasIconTheme(searchPaths, resolved))
        resolved = fallback;
    QString fallbackTheme = QStringLiteral("hicolor");
    if (resolved != preferred && hasIconTheme(searchPaths, preferred))
        fallbackTheme = preferred;
    else if (resolved != alternate && hasIconTheme(searchPaths, alternate))
        fallbackTheme = alternate;
    QIcon::setFallbackThemeName(fallbackTheme);
    QIcon::setThemeName(resolved);
    if (m_iconThemeName != resolved) {
        m_iconThemeName = resolved;
        ++m_iconRevision;
        qInfo().noquote() << "[theme] icon theme requested:" << (iconTheme.isEmpty() ? QStringLiteral("<unset>") : iconTheme)
                          << "resolved:" << resolved << "fallback:" << fallbackTheme
                          << "colorScheme:" << (darkWindow ? QStringLiteral("dark") : QStringLiteral("light"))
                          << "searchPaths:" << searchPaths.join(QStringLiteral(", "));
        if (!iconTheme.isEmpty() && resolved != iconTheme)
            qWarning().noquote() << "[theme] icon theme" << iconTheme
                                 << "has no index.theme in search paths; using" << resolved;
    }

    Q_EMIT changed();
}
