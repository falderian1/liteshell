#pragma once

#include <QObject>
#include <QString>
#include <QStringList>

class PowerManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool batteryAvailable READ batteryAvailable NOTIFY changed)
    Q_PROPERTY(int batteryPercent READ batteryPercent NOTIFY changed)
    Q_PROPERTY(bool charging READ charging NOTIFY changed)
    Q_PROPERTY(bool onBattery READ onBattery NOTIFY changed)
    Q_PROPERTY(bool profilesAvailable READ profilesAvailable NOTIFY changed)
    Q_PROPERTY(QString profile READ profile NOTIFY changed)
    Q_PROPERTY(QStringList profiles READ profiles NOTIFY changed)

public:
    explicit PowerManager(QObject *parent = nullptr);

    bool batteryAvailable() const { return m_batteryAvailable; }
    int batteryPercent() const { return m_batteryPercent; }
    bool charging() const { return m_charging; }
    bool onBattery() const { return m_onBattery; }
    bool profilesAvailable() const { return m_profilesAvailable; }
    QString profile() const { return m_profile; }
    QStringList profiles() const { return m_profiles; }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void setProfile(const QString &profile);

Q_SIGNALS:
    void changed();

private:
    void refreshBattery();
    void refreshProfiles();

    bool m_batteryAvailable = false;
    int m_batteryPercent = 0;
    bool m_charging = false;
    bool m_onBattery = false;
    bool m_profilesAvailable = false;
    QString m_profile;
    QStringList m_profiles;
};
