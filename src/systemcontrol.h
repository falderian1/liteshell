#pragma once

#include <QObject>
#include <QString>
#include <QStringList>

#include <functional>

class SystemControl : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int volume READ volume NOTIFY changed)
    Q_PROPERTY(bool volumeAvailable READ volumeAvailable NOTIFY changed)
    Q_PROPERTY(bool muted READ muted NOTIFY changed)
    Q_PROPERTY(int brightness READ brightness NOTIFY changed)
    Q_PROPERTY(bool brightnessAvailable READ brightnessAvailable NOTIFY changed)
    Q_PROPERTY(bool wifiEnabled READ wifiEnabled NOTIFY changed)
    Q_PROPERTY(bool wifiAvailable READ wifiAvailable NOTIFY changed)
    Q_PROPERTY(bool bluetoothEnabled READ bluetoothEnabled NOTIFY changed)
    Q_PROPERTY(bool bluetoothAvailable READ bluetoothAvailable NOTIFY changed)
    Q_PROPERTY(bool darkMode READ darkMode NOTIFY changed)
    Q_PROPERTY(bool colorSchemeAvailable READ colorSchemeAvailable NOTIFY changed)

public:
    explicit SystemControl(QObject *parent = nullptr);

    int volume() const { return m_volume; }
    bool volumeAvailable() const { return m_volumeAvailable; }
    bool muted() const { return m_muted; }
    int brightness() const { return m_brightness; }
    bool brightnessAvailable() const { return m_brightnessAvailable; }
    bool wifiEnabled() const { return m_wifiEnabled; }
    bool wifiAvailable() const { return m_wifiAvailable; }
    bool bluetoothEnabled() const { return m_bluetoothEnabled; }
    bool bluetoothAvailable() const { return m_bluetoothAvailable; }
    bool darkMode() const { return m_darkMode; }
    bool colorSchemeAvailable() const { return m_colorSchemeAvailable; }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void setVolume(int percent);
    Q_INVOKABLE void toggleMute();
    Q_INVOKABLE void setDarkMode(bool enabled);
    Q_INVOKABLE void toggleDarkMode();
    Q_INVOKABLE void setBrightness(int percent);
    Q_INVOKABLE void setWifiEnabled(bool enabled);
    Q_INVOKABLE void setBluetoothEnabled(bool enabled);
    Q_INVOKABLE void openSettings();
    Q_INVOKABLE void openSettingsSection(const QString &module);
    Q_INVOKABLE void suspend();
    Q_INVOKABLE void reboot();
    Q_INVOKABLE void powerOff();

Q_SIGNALS:
    void changed();
    void osdRequested(const QString &kind, int value, bool muted);

private:
    void queryVolume();
    void queryWpctlVolume();
    void queryPactlVolume();
    void queryBrightness();
    void queryBrightnessPowerDevil();
    void queryBrightnessFallback();
    void queryBrightnessSysfs();
    bool writeBacklightSysfs(int raw);
    bool writeBacklightLogind(int raw);
    void queryWifi();
    void queryBluetooth();
    void queryColorScheme();
    void runQuery(const QString &program, const QStringList &args,
                  const std::function<void(const QString &)> &callback);
    void runDetached(const QString &program, const QStringList &args);
    void systemAction(const QString &action);

    int m_volume = 0;
    bool m_volumeAvailable = false;
    bool m_muted = false;
    QString m_volumeBackend;
    int m_brightness = 0;
    bool m_brightnessAvailable = false;
    QString m_brightnessBackend;
    int m_brightnessMax = 0;
    QString m_backlightName;
    int m_backlightMax = 0;
    bool m_wifiEnabled = false;
    bool m_wifiAvailable = false;
    bool m_bluetoothEnabled = false;
    bool m_bluetoothAvailable = false;
    bool m_darkMode = true;
    bool m_colorSchemeAvailable = false;
};
