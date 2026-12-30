#include "config.h"

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
#include <QUrl>
#include <QtGlobal>

namespace {
const QStringList kModuleIds = {
    QStringLiteral("launcher"), QStringLiteral("tasks"), QStringLiteral("spacer"),
    QStringLiteral("media"), QStringLiteral("vitals"), QStringLiteral("tray"),
    QStringLiteral("status"), QStringLiteral("clock"), QStringLiteral("controls")
};
const QStringList kStatusIds = {
    QStringLiteral("volume"), QStringLiteral("notifications"),
    QStringLiteral("bluetooth"), QStringLiteral("display"),
    QStringLiteral("clipboard")
};
}

Config::Config(QObject *parent)
    : QObject(parent), m_persistTimer(this)
{
    m_persistTimer.setSingleShot(true);
    m_persistTimer.setInterval(400);
    connect(&m_persistTimer, &QTimer::timeout, this, &Config::flushPersist);
    QSettings settings(QStringLiteral("liteshell"), QStringLiteral("liteshell"));
    m_panelHeight = qBound(40, settings.value(QStringLiteral("panelHeight"), 44).toInt(), 72);
    m_panelOpacity = qBound(0.2, settings.value(QStringLiteral("panelOpacity"), 0.93).toDouble(), 1.0);
    m_panelRadius = qBound(0, settings.value(QStringLiteral("panelRadius"), 6).toInt(), 24);
    m_panelMargin = qBound(0, settings.value(QStringLiteral("panelMargin"), 4).toInt(), 8);
    m_panelPosition = settings.value(QStringLiteral("panelPosition"), QStringLiteral("bottom")).toString();
    if (m_panelPosition != QLatin1String("top") && m_panelPosition != QLatin1String("bottom"))
        m_panelPosition = QStringLiteral("bottom");
    m_barSize = settings.value(QStringLiteral("barSize"), QStringLiteral("normal")).toString();
    if (m_barSize != QLatin1String("compact") && m_barSize != QLatin1String("large"))
        m_barSize = QStringLiteral("normal");

    m_showLauncher = settings.value(QStringLiteral("showLauncher"), true).toBool();
    m_showTasks = settings.value(QStringLiteral("showTasks"), true).toBool();
    m_showMedia = settings.value(QStringLiteral("showMedia"), true).toBool();
    m_showTrayMedia = settings.value(QStringLiteral("showTrayMedia"), true).toBool();
    m_showVitals = settings.value(QStringLiteral("showVitals"), true).toBool();
    m_showTray = settings.value(QStringLiteral("showTray"), true).toBool();
    m_showStatus = settings.value(QStringLiteral("showStatus"), true).toBool();
    m_showClock = settings.value(QStringLiteral("showClock"), true).toBool();
    m_showControls = settings.value(QStringLiteral("showControls"), true).toBool();
    m_taskLabels = settings.value(QStringLiteral("taskLabels"), false).toBool();
    m_clock24h = settings.value(QStringLiteral("clock24h"), true).toBool();
    m_clockSeconds = settings.value(QStringLiteral("clockSeconds"), false).toBool();
    m_clockInlineDate = settings.value(QStringLiteral("clockInlineDate"), false).toBool();
    m_showDate = settings.value(QStringLiteral("showDate"), true).toBool();
    m_dateFormat = settings.value(QStringLiteral("dateFormat"), QStringLiteral("ddd dd MMM")).toString();
    if (m_dateFormat.isEmpty())
        m_dateFormat = QStringLiteral("ddd dd MMM");
    m_wallpaper = settings.value(QStringLiteral("wallpaper"), QString()).toString().trimmed();
    if (m_wallpaper.startsWith(QStringLiteral("file:")))
        m_wallpaper = QUrl(m_wallpaper).toLocalFile();
    m_moduleOrder = normalizeOrder(settings.value(QStringLiteral("moduleOrder"), defaultModuleOrder()).toString(), kModuleIds);
    m_statusOrder = normalizeOrder(settings.value(QStringLiteral("statusOrder"), defaultStatusOrder()).toString(), kStatusIds);
    m_trayOverflow = settings.value(QStringLiteral("trayOverflow"), QStringLiteral("menu")).toString();
    if (m_trayOverflow != QLatin1String("hide") && m_trayOverflow != QLatin1String("all"))
        m_trayOverflow = QStringLiteral("menu");
    m_trayMaxIcons = qBound(0, settings.value(QStringLiteral("trayMaxIcons"), 5).toInt(), 12);
    m_showVitalsCpu = settings.value(QStringLiteral("showVitalsCpu"), true).toBool();
    m_showVitalsGpu = settings.value(QStringLiteral("showVitalsGpu"), true).toBool();
    m_showVitalsMem = settings.value(QStringLiteral("showVitalsMem"), true).toBool();
    m_showVitalsCpuTemp = settings.value(QStringLiteral("showVitalsCpuTemp"), true).toBool();
    m_showVitalsGpuTemp = settings.value(QStringLiteral("showVitalsGpuTemp"), true).toBool();
    m_showStatusVolume = settings.value(QStringLiteral("showStatusVolume"), true).toBool();
    m_showStatusNotifications = settings.value(QStringLiteral("showStatusNotifications"), true).toBool();
    m_showStatusBluetooth = settings.value(QStringLiteral("showStatusBluetooth"), true).toBool();
    m_showStatusDisplay = settings.value(QStringLiteral("showStatusDisplay"), true).toBool();
    m_showStatusClipboard = settings.value(QStringLiteral("showStatusClipboard"), true).toBool();
    m_barFontSize = qBound(8, settings.value(QStringLiteral("barFontSize"), 11).toInt(), 18);
    m_dataFontSize = qBound(8, settings.value(QStringLiteral("dataFontSize"), 10).toInt(), 18);
    m_barIconSize = qBound(12, settings.value(QStringLiteral("barIconSize"), 18).toInt(), 28);
}

QString Config::defaultModuleOrder()
{
    return QStringLiteral("launcher,tasks,spacer,media,vitals,tray,status,clock,controls");
}

QString Config::defaultStatusOrder()
{
    return QStringLiteral("volume,notifications,bluetooth,display,clipboard");
}

QString Config::normalizeOrder(const QString &value, const QStringList &valid)
{
    QStringList input = value.split(QLatin1Char(','), Qt::SkipEmptyParts);
    QStringList out;
    for (const QString &raw : input) {
        const QString id = raw.trimmed();
        if (valid.contains(id) && !out.contains(id))
            out.append(id);
    }
    for (const QString &id : valid) {
        if (!out.contains(id))
            out.append(id);
    }
    return out.join(QLatin1Char(','));
}

QString Config::wallpaperUrl() const
{
    QString path = m_wallpaper;
    if (path.isEmpty()) {
        if (!m_wallpaperDetected) {
            m_cachedWallpaper = detectPlasmaWallpaper();
            m_wallpaperDetected = true;
        }
        path = m_cachedWallpaper;
    }
    if (path.isEmpty() || !QFileInfo::exists(path))
        return {};
    return QUrl::fromLocalFile(path).toString(QUrl::FullyEncoded);
}

QString Config::detectPlasmaWallpaper()
{
    const QString configDir =
        QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    const QString path = configDir + QStringLiteral("/plasma-org.kde.plasma.desktop-appletsrc");
    const QString home = QDir::homePath();
    const QStringList imageFilters = {
        QStringLiteral("*.jpg"), QStringLiteral("*.jpeg"),
        QStringLiteral("*.png"), QStringLiteral("*.webp"),
        QStringLiteral("*.avif"), QStringLiteral("*.bmp")
    };

    auto resolve = [&home, &imageFilters](QString value) -> QString {
        value = value.trimmed();
        while (value.size() >= 2 && value.startsWith(QLatin1Char('"'))
               && value.endsWith(QLatin1Char('"')))
            value = value.mid(1, value.size() - 2).trimmed();
        if (value.isEmpty())
            return {};
        if (value.startsWith(QStringLiteral("file:")))
            value = QUrl(value).toLocalFile();
        if (value.startsWith(QStringLiteral("$HOME")))
            value = home + value.mid(5);
        else if (value.startsWith(QStringLiteral("~/")))
            value = home + value.mid(1);
        if (value.startsWith(QLatin1Char('/'))) {
            const QFileInfo info(value);
            if (info.isFile())
                return info.absoluteFilePath();
            if (info.isDir()) {
                const QFileInfoList files =
                    QDir(value).entryInfoList(imageFilters, QDir::Files, QDir::Name);
                if (files.isEmpty())
                    return {};
                // Wallpaper packages ship several resolutions including
                // portrait; prefer a landscape 16:9 image, largest first.
                static const QRegularExpression dimRe(
                    QStringLiteral("(\\d+)x(\\d+)"));
                QFileInfo best = files.first();
                bool haveBest = false;
                bool bestLandscape = false;
                double bestDiff = 0.0;
                qint64 bestArea = 0;
                for (const QFileInfo &fi : files) {
                    int w = 0;
                    int h = 0;
                    const auto match = dimRe.match(fi.completeBaseName());
                    if (match.hasMatch()) {
                        w = match.captured(1).toInt();
                        h = match.captured(2).toInt();
                    } else {
                        const QSize sz = QImageReader(fi.absoluteFilePath()).size();
                        w = sz.width();
                        h = sz.height();
                    }
                    if (w <= 0 || h <= 0)
                        continue;
                    const bool landscape = w >= h;
                    const double ratio = static_cast<double>(w) / h;
                    const double diff = qAbs(ratio - 16.0 / 9.0);
                    const qint64 area = qint64(w) * h;
                    bool better = !haveBest;
                    if (!better) {
                        if (landscape != bestLandscape)
                            better = landscape;
                        else if (qAbs(diff - bestDiff) > 0.01)
                            better = diff < bestDiff;
                        else
                            better = area > bestArea;
                    }
                    if (better) {
                        haveBest = true;
                        best = fi;
                        bestLandscape = landscape;
                        bestDiff = diff;
                        bestArea = area;
                    }
                }
                return best.absoluteFilePath();
            }
            return {};
        }
        const QFileInfo relHome(home + QLatin1Char('/') + value);
        if (relHome.isFile())
            return relHome.absoluteFilePath();
        return {};
    };
    auto resolveList = [&resolve](const QString &value) -> QString {
        const QStringList parts = value.split(QLatin1Char(','));
        for (QString part : parts) {
            const QString resolved = resolve(part);
            if (!resolved.isEmpty())
                return resolved;
        }
        return {};
    };

    auto scanFile = [&resolve, &resolveList](const QString &filePath) -> QString {
        if (!QFileInfo::exists(filePath))
            return {};
        // QSettings understands KConfig section names. Accept image/slide/
        // wallpaper values resolving to an existing image or slideshow dir.
        QSettings plasma(filePath, QSettings::IniFormat);
        const QStringList keys = plasma.allKeys();
        for (const QString &key : keys) {
            const QString lowerKey = key.toLower();
            if (!lowerKey.contains(QStringLiteral("wallpaper"))
                && !lowerKey.contains(QStringLiteral("image"))
                && !lowerKey.contains(QStringLiteral("slide")))
                continue;
            const QString value = plasma.value(key).toString();
            const bool slideshow = lowerKey.contains(QStringLiteral("slide"));
            const QString resolved =
                slideshow ? resolveList(value) : resolve(value);
            if (!resolved.isEmpty()) {
                qInfo().noquote() << "[wallpaper] config" << filePath
                                  << "key" << key << "->" << resolved;
                return resolved;
            }
        }
        // Fallback for non-standard formatting in the raw file.
        QFile f(filePath);
        if (f.open(QIODevice::ReadOnly)) {
            const QString text = QString::fromUtf8(f.readAll());
            static const QRegularExpression re(
                QStringLiteral("(?im)^\\s*(?:Image|SlidePaths)\\s*=\\s*([^\\n]+)"));
            auto it = re.globalMatch(text);
            while (it.hasNext()) {
                const QString resolved = resolveList(it.next().captured(1));
                if (!resolved.isEmpty()) {
                    qInfo().noquote() << "[wallpaper] raw config" << filePath
                                      << "->" << resolved;
                    return resolved;
                }
            }
        }
        return {};
    };

    // 1. Explicit containment wallpaper in Plasma's desktop appletsrc.
    QString found = scanFile(path);
    if (!found.isEmpty())
        return found;

    // 2. Plasma 6 often keeps no Image key in appletsrc: the wallpaper comes
    // from the active Look-and-Feel package defaults.
    QStringList packages;
    const QString kdeglobals = configDir + QStringLiteral("/kdeglobals");
    QSettings kde(kdeglobals, QSettings::IniFormat);
    kde.beginGroup(QStringLiteral("KDE"));
    const QString lookAndFeel = kde.value(QStringLiteral("LookAndFeelPackage")).toString().trimmed();
    kde.endGroup();
    if (!lookAndFeel.isEmpty())
        packages.append(lookAndFeel);
    packages << QStringLiteral("org.kde.breezedark.desktop")
             << QStringLiteral("org.kde.breeze.desktop")
             << QStringLiteral("org.kde.breezetwilight.desktop");
    packages.removeDuplicates();
    for (const QString &pkg : packages) {
        const QStringList candidates = {
            home + QStringLiteral("/.local/share/plasma/look-and-feel/") + pkg
                + QStringLiteral("/contents/defaults"),
            QStringLiteral("/usr/share/plasma/look-and-feel/") + pkg
                + QStringLiteral("/contents/defaults"),
            QStringLiteral("/usr/local/share/plasma/look-and-feel/") + pkg
                + QStringLiteral("/contents/defaults")
        };
        for (const QString &candidate : candidates) {
            found = scanFile(candidate);
            if (!found.isEmpty()) {
                qInfo().noquote() << "[wallpaper] look-and-feel" << pkg << "->" << found;
                return found;
            }
        }
    }

    // 3. Final fallback: installed default wallpapers (Next, or any packaged
    // wallpapers/<Name>/contents/images directory).
    QStringList roots = {
        QStringLiteral("/usr/share/wallpapers"),
        QStringLiteral("/usr/local/share/wallpapers"),
        home + QStringLiteral("/.local/share/wallpapers")
    };
    for (const QString &root : roots) {
        if (!QFileInfo::exists(root))
            continue;
        QDir dir(root);
        QStringList names = dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot,
                                          QDir::Name);
        if (QFileInfo::exists(root + QStringLiteral("/Next/contents/images")))
            names.prepend(QStringLiteral("Next"));
        for (const QString &name : names) {
            found = resolve(root + QLatin1Char('/') + name
                            + QStringLiteral("/contents/images"));
            if (!found.isEmpty()) {
                qInfo().noquote() << "[wallpaper] packaged default" << found;
                return found;
            }
        }
    }
    qWarning().noquote() << "[wallpaper] no existing image found in" << path;
    return {};
}

Config::~Config()
{
    flushPersist();
}

void Config::persist(const QString &key, const QVariant &value)
{
    // Coalesce bursts (slider drags, size presets) into one sync.
    m_pending.insert(key, value);
    m_persistTimer.start();
}

void Config::flushPersist()
{
    if (m_pending.isEmpty())
        return;
    QSettings settings(QStringLiteral("liteshell"), QStringLiteral("liteshell"));
    for (auto it = m_pending.constBegin(); it != m_pending.constEnd(); ++it)
        settings.setValue(it.key(), it.value());
    settings.sync();
    m_pending.clear();
}

void Config::emitAll()
{
    Q_EMIT panelHeightChanged();
    Q_EMIT panelOpacityChanged();
    Q_EMIT panelRadiusChanged();
    Q_EMIT panelMarginChanged();
    Q_EMIT panelPositionChanged();
    Q_EMIT barSizeChanged();
    Q_EMIT showLauncherChanged();
    Q_EMIT showTasksChanged();
    Q_EMIT showMediaChanged();
    Q_EMIT showTrayMediaChanged();
    Q_EMIT showVitalsChanged();
    Q_EMIT showTrayChanged();
    Q_EMIT showStatusChanged();
    Q_EMIT showClockChanged();
    Q_EMIT showControlsChanged();
    Q_EMIT taskLabelsChanged();
    Q_EMIT clock24hChanged();
    Q_EMIT clockSecondsChanged();
    Q_EMIT clockInlineDateChanged();
    Q_EMIT showDateChanged();
    Q_EMIT dateFormatChanged();
    Q_EMIT wallpaperChanged();
    Q_EMIT moduleOrderChanged();
    Q_EMIT statusOrderChanged();
    Q_EMIT trayOverflowChanged();
    Q_EMIT trayMaxIconsChanged();
    Q_EMIT showVitalsCpuChanged();
    Q_EMIT showVitalsGpuChanged();
    Q_EMIT showVitalsMemChanged();
    Q_EMIT showVitalsCpuTempChanged();
    Q_EMIT showVitalsGpuTempChanged();
    Q_EMIT showStatusVolumeChanged();
    Q_EMIT showStatusNotificationsChanged();
    Q_EMIT showStatusBluetoothChanged();
    Q_EMIT showStatusDisplayChanged();
    Q_EMIT showStatusClipboardChanged();
    Q_EMIT barFontSizeChanged();
    Q_EMIT dataFontSizeChanged();
    Q_EMIT barIconSizeChanged();
}

void Config::setPanelHeight(int value)
{
    value = qBound(40, value, 72);
    if (m_panelHeight == value) return;
    m_panelHeight = value;
    persist(QStringLiteral("panelHeight"), value);
    Q_EMIT panelHeightChanged();
}

void Config::setPanelOpacity(double value)
{
    value = qBound(0.2, value, 1.0);
    if (qFuzzyCompare(m_panelOpacity, value)) return;
    m_panelOpacity = value;
    persist(QStringLiteral("panelOpacity"), value);
    Q_EMIT panelOpacityChanged();
}

void Config::setPanelRadius(int value)
{
    value = qBound(0, value, 24);
    if (m_panelRadius == value) return;
    m_panelRadius = value;
    persist(QStringLiteral("panelRadius"), value);
    Q_EMIT panelRadiusChanged();
}

void Config::setPanelMargin(int value)
{
    value = qBound(0, value, 8);
    if (m_panelMargin == value) return;
    m_panelMargin = value;
    persist(QStringLiteral("panelMargin"), value);
    Q_EMIT panelMarginChanged();
}

void Config::setPanelPosition(const QString &value)
{
    if (value != QLatin1String("top") && value != QLatin1String("bottom")) return;
    if (m_panelPosition == value) return;
    m_panelPosition = value;
    persist(QStringLiteral("panelPosition"), value);
    Q_EMIT panelPositionChanged();
}

void Config::setBarSize(const QString &value)
{
    const QString v = (value == QLatin1String("compact") || value == QLatin1String("large"))
        ? value : QStringLiteral("normal");
    if (m_barSize == v) return;
    m_barSize = v;
    persist(QStringLiteral("barSize"), v);
    Q_EMIT barSizeChanged();
}

#define BOOL_SETTER(Prop, m, sig, key) \
void Config::set##Prop(bool value) { \
    if (m == value) return; \
    m = value; persist(QStringLiteral(key), value); Q_EMIT sig(); \
}

BOOL_SETTER(ShowLauncher, m_showLauncher, showLauncherChanged, "showLauncher")
BOOL_SETTER(ShowTasks, m_showTasks, showTasksChanged, "showTasks")
BOOL_SETTER(ShowMedia, m_showMedia, showMediaChanged, "showMedia")
BOOL_SETTER(ShowTrayMedia, m_showTrayMedia, showTrayMediaChanged, "showTrayMedia")
BOOL_SETTER(ShowVitals, m_showVitals, showVitalsChanged, "showVitals")
BOOL_SETTER(ShowTray, m_showTray, showTrayChanged, "showTray")
BOOL_SETTER(ShowStatus, m_showStatus, showStatusChanged, "showStatus")
BOOL_SETTER(ShowClock, m_showClock, showClockChanged, "showClock")
BOOL_SETTER(ShowControls, m_showControls, showControlsChanged, "showControls")
BOOL_SETTER(TaskLabels, m_taskLabels, taskLabelsChanged, "taskLabels")
BOOL_SETTER(Clock24h, m_clock24h, clock24hChanged, "clock24h")
BOOL_SETTER(ClockSeconds, m_clockSeconds, clockSecondsChanged, "clockSeconds")
BOOL_SETTER(ClockInlineDate, m_clockInlineDate, clockInlineDateChanged, "clockInlineDate")
BOOL_SETTER(ShowDate, m_showDate, showDateChanged, "showDate")
BOOL_SETTER(ShowVitalsCpu, m_showVitalsCpu, showVitalsCpuChanged, "showVitalsCpu")
BOOL_SETTER(ShowVitalsGpu, m_showVitalsGpu, showVitalsGpuChanged, "showVitalsGpu")
BOOL_SETTER(ShowVitalsMem, m_showVitalsMem, showVitalsMemChanged, "showVitalsMem")
BOOL_SETTER(ShowVitalsCpuTemp, m_showVitalsCpuTemp, showVitalsCpuTempChanged, "showVitalsCpuTemp")
BOOL_SETTER(ShowVitalsGpuTemp, m_showVitalsGpuTemp, showVitalsGpuTempChanged, "showVitalsGpuTemp")
BOOL_SETTER(ShowStatusVolume, m_showStatusVolume, showStatusVolumeChanged, "showStatusVolume")
BOOL_SETTER(ShowStatusNotifications, m_showStatusNotifications, showStatusNotificationsChanged, "showStatusNotifications")
BOOL_SETTER(ShowStatusBluetooth, m_showStatusBluetooth, showStatusBluetoothChanged, "showStatusBluetooth")
BOOL_SETTER(ShowStatusDisplay, m_showStatusDisplay, showStatusDisplayChanged, "showStatusDisplay")
BOOL_SETTER(ShowStatusClipboard, m_showStatusClipboard, showStatusClipboardChanged, "showStatusClipboard")
#undef BOOL_SETTER

#define INT_SETTER(Prop, m, sig, key, lo, hi) \
void Config::set##Prop(int value) { \
    value = qBound(lo, value, hi); \
    if (m == value) return; \
    m = value; persist(QStringLiteral(key), value); Q_EMIT sig(); \
}

INT_SETTER(TrayMaxIcons, m_trayMaxIcons, trayMaxIconsChanged, "trayMaxIcons", 0, 12)
INT_SETTER(BarFontSize, m_barFontSize, barFontSizeChanged, "barFontSize", 8, 18)
INT_SETTER(DataFontSize, m_dataFontSize, dataFontSizeChanged, "dataFontSize", 8, 18)
INT_SETTER(BarIconSize, m_barIconSize, barIconSizeChanged, "barIconSize", 12, 28)
#undef INT_SETTER

void Config::setDateFormat(const QString &value)
{
    const QString v = value.trimmed().isEmpty() ? QStringLiteral("ddd dd MMM") : value.trimmed();
    if (m_dateFormat == v) return;
    m_dateFormat = v;
    persist(QStringLiteral("dateFormat"), v);
    Q_EMIT dateFormatChanged();
}

void Config::setWallpaper(const QString &value)
{
    QString v = value.trimmed();
    if (v.startsWith(QStringLiteral("file:")))
        v = QUrl(v).toLocalFile();
    if (m_wallpaper == v) return;
    m_wallpaper = v;
    m_cachedWallpaper.clear();
    m_wallpaperDetected = false;
    persist(QStringLiteral("wallpaper"), v);
    Q_EMIT wallpaperChanged();
}

void Config::setModuleOrder(const QString &value)
{
    const QString v = normalizeOrder(value, kModuleIds);
    if (m_moduleOrder == v) return;
    m_moduleOrder = v;
    persist(QStringLiteral("moduleOrder"), v);
    Q_EMIT moduleOrderChanged();
}

void Config::setStatusOrder(const QString &value)
{
    const QString v = normalizeOrder(value, kStatusIds);
    if (m_statusOrder == v) return;
    m_statusOrder = v;
    persist(QStringLiteral("statusOrder"), v);
    Q_EMIT statusOrderChanged();
}

void Config::setTrayOverflow(const QString &value)
{
    const QString v = (value == QLatin1String("hide") || value == QLatin1String("all"))
        ? value : QStringLiteral("menu");
    if (m_trayOverflow == v) return;
    m_trayOverflow = v;
    persist(QStringLiteral("trayOverflow"), v);
    Q_EMIT trayOverflowChanged();
}

void Config::applySizePreset(const QString &preset)
{
    if (preset == QLatin1String("compact")) {
        setPanelHeight(40);
        setPanelRadius(4);
        setBarFontSize(10);
        setDataFontSize(9);
        setBarIconSize(15);
    } else if (preset == QLatin1String("large")) {
        setPanelHeight(56);
        setPanelRadius(8);
        setBarFontSize(12);
        setDataFontSize(11);
        setBarIconSize(21);
    } else {
        setPanelHeight(44);
        setPanelRadius(6);
        setBarFontSize(11);
        setDataFontSize(10);
        setBarIconSize(18);
    }
    setBarSize(preset == QLatin1String("compact") || preset == QLatin1String("large")
        ? preset : QStringLiteral("normal"));
}

void Config::resetDefaults()
{
    m_persistTimer.stop();
    m_pending.clear();
    m_panelHeight = 44;
    m_panelOpacity = 0.93;
    m_panelRadius = 6;
    m_panelMargin = 4;
    m_panelPosition = QStringLiteral("bottom");
    m_barSize = QStringLiteral("normal");
    m_showLauncher = true;
    m_showTasks = true;
    m_showMedia = true;
    m_showTrayMedia = true;
    m_showVitals = true;
    m_showTray = true;
    m_showStatus = true;
    m_showClock = true;
    m_showControls = true;
    m_taskLabels = false;
    m_clock24h = true;
    m_clockSeconds = false;
    m_clockInlineDate = false;
    m_showDate = true;
    m_dateFormat = QStringLiteral("ddd dd MMM");
    m_wallpaper.clear();
    m_cachedWallpaper.clear();
    m_wallpaperDetected = false;
    m_moduleOrder = defaultModuleOrder();
    m_statusOrder = defaultStatusOrder();
    m_trayOverflow = QStringLiteral("menu");
    m_trayMaxIcons = 5;
    m_showVitalsCpu = true;
    m_showVitalsGpu = true;
    m_showVitalsMem = true;
    m_showVitalsCpuTemp = true;
    m_showVitalsGpuTemp = true;
    m_showStatusVolume = true;
    m_showStatusNotifications = true;
    m_showStatusBluetooth = true;
    m_showStatusDisplay = true;
    m_showStatusClipboard = true;
    m_barFontSize = 11;
    m_dataFontSize = 10;
    m_barIconSize = 18;
    QSettings settings(QStringLiteral("liteshell"), QStringLiteral("liteshell"));
    settings.clear();
    settings.sync();
    emitAll();
}
