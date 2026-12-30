#pragma once

#include <QHash>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QVariant>

class Config : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int panelHeight READ panelHeight WRITE setPanelHeight NOTIFY panelHeightChanged)
    Q_PROPERTY(double panelOpacity READ panelOpacity WRITE setPanelOpacity NOTIFY panelOpacityChanged)
    Q_PROPERTY(int panelRadius READ panelRadius WRITE setPanelRadius NOTIFY panelRadiusChanged)
    Q_PROPERTY(int panelMargin READ panelMargin WRITE setPanelMargin NOTIFY panelMarginChanged)
    Q_PROPERTY(QString panelPosition READ panelPosition WRITE setPanelPosition NOTIFY panelPositionChanged)
    Q_PROPERTY(QString barSize READ barSize WRITE setBarSize NOTIFY barSizeChanged)
    Q_PROPERTY(bool showLauncher READ showLauncher WRITE setShowLauncher NOTIFY showLauncherChanged)
    Q_PROPERTY(bool showTasks READ showTasks WRITE setShowTasks NOTIFY showTasksChanged)
    Q_PROPERTY(bool showMedia READ showMedia WRITE setShowMedia NOTIFY showMediaChanged)
    Q_PROPERTY(bool showTrayMedia READ showTrayMedia WRITE setShowTrayMedia NOTIFY showTrayMediaChanged)
    Q_PROPERTY(bool showVitals READ showVitals WRITE setShowVitals NOTIFY showVitalsChanged)
    Q_PROPERTY(bool showTray READ showTray WRITE setShowTray NOTIFY showTrayChanged)
    Q_PROPERTY(bool showStatus READ showStatus WRITE setShowStatus NOTIFY showStatusChanged)
    Q_PROPERTY(bool showClock READ showClock WRITE setShowClock NOTIFY showClockChanged)
    Q_PROPERTY(bool showControls READ showControls WRITE setShowControls NOTIFY showControlsChanged)
    Q_PROPERTY(bool taskLabels READ taskLabels WRITE setTaskLabels NOTIFY taskLabelsChanged)
    Q_PROPERTY(bool clock24h READ clock24h WRITE setClock24h NOTIFY clock24hChanged)
    Q_PROPERTY(bool clockSeconds READ clockSeconds WRITE setClockSeconds NOTIFY clockSecondsChanged)
    Q_PROPERTY(bool clockInlineDate READ clockInlineDate WRITE setClockInlineDate NOTIFY clockInlineDateChanged)
    Q_PROPERTY(bool showDate READ showDate WRITE setShowDate NOTIFY showDateChanged)
    Q_PROPERTY(QString dateFormat READ dateFormat WRITE setDateFormat NOTIFY dateFormatChanged)
    Q_PROPERTY(QString wallpaper READ wallpaper WRITE setWallpaper NOTIFY wallpaperChanged)
    Q_PROPERTY(QString wallpaperUrl READ wallpaperUrl NOTIFY wallpaperChanged)
    Q_PROPERTY(QString moduleOrder READ moduleOrder WRITE setModuleOrder NOTIFY moduleOrderChanged)
    Q_PROPERTY(QString statusOrder READ statusOrder WRITE setStatusOrder NOTIFY statusOrderChanged)
    Q_PROPERTY(QString trayOverflow READ trayOverflow WRITE setTrayOverflow NOTIFY trayOverflowChanged)
    Q_PROPERTY(int trayMaxIcons READ trayMaxIcons WRITE setTrayMaxIcons NOTIFY trayMaxIconsChanged)
    Q_PROPERTY(bool showVitalsCpu READ showVitalsCpu WRITE setShowVitalsCpu NOTIFY showVitalsCpuChanged)
    Q_PROPERTY(bool showVitalsGpu READ showVitalsGpu WRITE setShowVitalsGpu NOTIFY showVitalsGpuChanged)
    Q_PROPERTY(bool showVitalsMem READ showVitalsMem WRITE setShowVitalsMem NOTIFY showVitalsMemChanged)
    Q_PROPERTY(bool showVitalsCpuTemp READ showVitalsCpuTemp WRITE setShowVitalsCpuTemp NOTIFY showVitalsCpuTempChanged)
    Q_PROPERTY(bool showVitalsGpuTemp READ showVitalsGpuTemp WRITE setShowVitalsGpuTemp NOTIFY showVitalsGpuTempChanged)
    Q_PROPERTY(bool showStatusVolume READ showStatusVolume WRITE setShowStatusVolume NOTIFY showStatusVolumeChanged)
    Q_PROPERTY(bool showStatusNotifications READ showStatusNotifications WRITE setShowStatusNotifications NOTIFY showStatusNotificationsChanged)
    Q_PROPERTY(bool showStatusBluetooth READ showStatusBluetooth WRITE setShowStatusBluetooth NOTIFY showStatusBluetoothChanged)
    Q_PROPERTY(bool showStatusDisplay READ showStatusDisplay WRITE setShowStatusDisplay NOTIFY showStatusDisplayChanged)
    Q_PROPERTY(bool showStatusClipboard READ showStatusClipboard WRITE setShowStatusClipboard NOTIFY showStatusClipboardChanged)
    Q_PROPERTY(int barFontSize READ barFontSize WRITE setBarFontSize NOTIFY barFontSizeChanged)
    Q_PROPERTY(int dataFontSize READ dataFontSize WRITE setDataFontSize NOTIFY dataFontSizeChanged)
    Q_PROPERTY(int barIconSize READ barIconSize WRITE setBarIconSize NOTIFY barIconSizeChanged)

public:
    explicit Config(QObject *parent = nullptr);
    ~Config();

    int panelHeight() const { return m_panelHeight; }
    double panelOpacity() const { return m_panelOpacity; }
    int panelRadius() const { return m_panelRadius; }
    int panelMargin() const { return m_panelMargin; }
    QString panelPosition() const { return m_panelPosition; }
    QString barSize() const { return m_barSize; }
    bool showLauncher() const { return m_showLauncher; }
    bool showTasks() const { return m_showTasks; }
    bool showMedia() const { return m_showMedia; }
    bool showTrayMedia() const { return m_showTrayMedia; }
    bool showVitals() const { return m_showVitals; }
    bool showTray() const { return m_showTray; }
    bool showStatus() const { return m_showStatus; }
    bool showClock() const { return m_showClock; }
    bool showControls() const { return m_showControls; }
    bool taskLabels() const { return m_taskLabels; }
    bool clock24h() const { return m_clock24h; }
    bool clockSeconds() const { return m_clockSeconds; }
    bool clockInlineDate() const { return m_clockInlineDate; }
    bool showDate() const { return m_showDate; }
    QString dateFormat() const { return m_dateFormat; }
    QString wallpaper() const { return m_wallpaper; }
    QString wallpaperUrl() const;
    QString moduleOrder() const { return m_moduleOrder; }
    QString statusOrder() const { return m_statusOrder; }
    QString trayOverflow() const { return m_trayOverflow; }
    int trayMaxIcons() const { return m_trayMaxIcons; }
    bool showVitalsCpu() const { return m_showVitalsCpu; }
    bool showVitalsGpu() const { return m_showVitalsGpu; }
    bool showVitalsMem() const { return m_showVitalsMem; }
    bool showVitalsCpuTemp() const { return m_showVitalsCpuTemp; }
    bool showVitalsGpuTemp() const { return m_showVitalsGpuTemp; }
    bool showStatusVolume() const { return m_showStatusVolume; }
    bool showStatusNotifications() const { return m_showStatusNotifications; }
    bool showStatusBluetooth() const { return m_showStatusBluetooth; }
    bool showStatusDisplay() const { return m_showStatusDisplay; }
    bool showStatusClipboard() const { return m_showStatusClipboard; }
    int barFontSize() const { return m_barFontSize; }
    int dataFontSize() const { return m_dataFontSize; }
    int barIconSize() const { return m_barIconSize; }

    void setPanelHeight(int value);
    void setPanelOpacity(double value);
    void setPanelRadius(int value);
    void setPanelMargin(int value);
    void setPanelPosition(const QString &value);
    void setBarSize(const QString &value);
    void setShowLauncher(bool value);
    void setShowTasks(bool value);
    void setShowMedia(bool value);
    void setShowTrayMedia(bool value);
    void setShowVitals(bool value);
    void setShowTray(bool value);
    void setShowStatus(bool value);
    void setShowClock(bool value);
    void setShowControls(bool value);
    void setTaskLabels(bool value);
    void setClock24h(bool value);
    void setClockSeconds(bool value);
    void setClockInlineDate(bool value);
    void setShowDate(bool value);
    void setDateFormat(const QString &value);
    void setWallpaper(const QString &value);
    void setModuleOrder(const QString &value);
    void setStatusOrder(const QString &value);
    void setTrayOverflow(const QString &value);
    void setTrayMaxIcons(int value);
    void setShowVitalsCpu(bool value);
    void setShowVitalsGpu(bool value);
    void setShowVitalsMem(bool value);
    void setShowVitalsCpuTemp(bool value);
    void setShowVitalsGpuTemp(bool value);
    void setShowStatusVolume(bool value);
    void setShowStatusNotifications(bool value);
    void setShowStatusBluetooth(bool value);
    void setShowStatusDisplay(bool value);
    void setShowStatusClipboard(bool value);
    void setBarFontSize(int value);
    void setDataFontSize(int value);
    void setBarIconSize(int value);

    Q_INVOKABLE void applySizePreset(const QString &preset);
    Q_INVOKABLE void resetDefaults();

Q_SIGNALS:
    void panelHeightChanged();
    void panelOpacityChanged();
    void panelRadiusChanged();
    void panelMarginChanged();
    void panelPositionChanged();
    void barSizeChanged();
    void showLauncherChanged();
    void showTasksChanged();
    void showMediaChanged();
    void showTrayMediaChanged();
    void showVitalsChanged();
    void showTrayChanged();
    void showStatusChanged();
    void showClockChanged();
    void showControlsChanged();
    void taskLabelsChanged();
    void clock24hChanged();
    void clockSecondsChanged();
    void clockInlineDateChanged();
    void showDateChanged();
    void dateFormatChanged();
    void wallpaperChanged();
    void moduleOrderChanged();
    void statusOrderChanged();
    void trayOverflowChanged();
    void trayMaxIconsChanged();
    void showVitalsCpuChanged();
    void showVitalsGpuChanged();
    void showVitalsMemChanged();
    void showVitalsCpuTempChanged();
    void showVitalsGpuTempChanged();
    void showStatusVolumeChanged();
    void showStatusNotificationsChanged();
    void showStatusBluetoothChanged();
    void showStatusDisplayChanged();
    void showStatusClipboardChanged();
    void barFontSizeChanged();
    void dataFontSizeChanged();
    void barIconSizeChanged();

private:
    void persist(const QString &key, const QVariant &value);
    void flushPersist();
    void emitAll();
    static QString detectPlasmaWallpaper();
    static QString normalizeOrder(const QString &value, const QStringList &valid);
    static QString defaultModuleOrder();
    static QString defaultStatusOrder();

    int m_panelHeight = 44;
    double m_panelOpacity = 0.93;
    int m_panelRadius = 6;
    int m_panelMargin = 4;
    QString m_panelPosition = QStringLiteral("bottom");
    QString m_barSize = QStringLiteral("normal");
    bool m_showLauncher = true;
    bool m_showTasks = true;
    bool m_showMedia = true;
    bool m_showTrayMedia = true;
    bool m_showVitals = true;
    bool m_showTray = true;
    bool m_showStatus = true;
    bool m_showClock = true;
    bool m_showControls = true;
    bool m_taskLabels = false;
    bool m_clock24h = true;
    bool m_clockSeconds = false;
    bool m_clockInlineDate = false;
    bool m_showDate = true;
    QString m_dateFormat = QStringLiteral("ddd dd MMM");
    QString m_wallpaper;
    mutable QString m_cachedWallpaper;
    mutable bool m_wallpaperDetected = false;
    QString m_moduleOrder;
    QString m_statusOrder;
    QString m_trayOverflow = QStringLiteral("menu");
    int m_trayMaxIcons = 5;
    bool m_showVitalsCpu = true;
    bool m_showVitalsGpu = true;
    bool m_showVitalsMem = true;
    bool m_showVitalsCpuTemp = true;
    bool m_showVitalsGpuTemp = true;
    bool m_showStatusVolume = true;
    bool m_showStatusNotifications = true;
    bool m_showStatusBluetooth = true;
    bool m_showStatusDisplay = true;
    bool m_showStatusClipboard = true;
    int m_barFontSize = 11;
    int m_dataFontSize = 10;
    int m_barIconSize = 18;
    QTimer m_persistTimer;
    QHash<QString, QVariant> m_pending;
};
