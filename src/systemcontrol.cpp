#include "systemcontrol.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QProcessEnvironment>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>

#include <memory>

SystemControl::SystemControl(QObject *parent)
    : QObject(parent)
{
    auto *timer = new QTimer(this);
    timer->setInterval(5000);
    connect(timer, &QTimer::timeout, this, &SystemControl::refresh);
    timer->start();
    refresh();
}

void SystemControl::refresh()
{
    queryVolume();
    queryBrightness();
    queryWifi();
    queryBluetooth();
    queryColorScheme();
}

void SystemControl::runQuery(const QString &program, const QStringList &args,
                             const std::function<void(const QString &)> &callback)
{
    const QString exe = QStandardPaths::findExecutable(program);
    if (exe.isEmpty()) {
        callback(QString());
        return;
    }
    auto *process = new QProcess(this);
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("LC_ALL"), QStringLiteral("C"));
    process->setProcessEnvironment(env);
    process->setStandardErrorFile(QProcess::nullDevice());
    auto done = std::make_shared<bool>(false);
    auto complete = [process, callback, done](const QString &output) {
        if (*done)
            return;
        *done = true;
        process->deleteLater();
        callback(output);
    };
    connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [process, complete](int exitCode, QProcess::ExitStatus status) {
        QString out = QString::fromUtf8(process->readAllStandardOutput()).trimmed();
        out.remove(QRegularExpression(QStringLiteral("\\x1b\\[[0-9;]*[mK]")));
        complete(status == QProcess::NormalExit && exitCode == 0 ? out : QString());
    });
    connect(process, &QProcess::errorOccurred, this,
            [complete](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            complete(QString());
    });
    QTimer::singleShot(1500, process, [process]() {
        if (process->state() != QProcess::NotRunning)
            process->kill();
    });
    process->start(exe, args);
}

void SystemControl::runDetached(const QString &program, const QStringList &args)
{
    const QString exe = QStandardPaths::findExecutable(program);
    if (exe.isEmpty()) {
        qWarning() << "liteshell: executable not found:" << program;
        return;
    }
    QProcess::startDetached(exe, args);
}

void SystemControl::queryVolume()
{
    if (m_volumeBackend.isEmpty()) {
        if (!QStandardPaths::findExecutable(QStringLiteral("wpctl")).isEmpty())
            m_volumeBackend = QStringLiteral("wpctl");
        else if (!QStandardPaths::findExecutable(QStringLiteral("pactl")).isEmpty())
            m_volumeBackend = QStringLiteral("pactl");
    }
    if (m_volumeBackend == QLatin1String("wpctl"))
        queryWpctlVolume();
    else if (m_volumeBackend == QLatin1String("pactl"))
        queryPactlVolume();
    else if (m_volumeAvailable) {
        m_volumeAvailable = false;
        Q_EMIT changed();
    }
}

void SystemControl::queryWpctlVolume()
{
    runQuery(QStringLiteral("wpctl"),
             {QStringLiteral("get-volume"), QStringLiteral("@DEFAULT_AUDIO_SINK@")},
             [this](const QString &out) {
        static const QRegularExpression re(QStringLiteral("Volume:\\s*([0-9.]+)"));
        const QRegularExpressionMatch match = re.match(out);
        if (match.hasMatch()) {
            const int vol = qBound(0, qRound(match.captured(1).toDouble() * 100.0), 100);
            const bool muted = out.contains(QLatin1String("[MUTED]"));
            if (m_volume == vol && m_muted == muted && m_volumeAvailable)
                return;
            m_volume = vol;
            m_muted = muted;
            m_volumeAvailable = true;
            Q_EMIT changed();
        } else if (m_volumeAvailable) {
            m_volumeAvailable = false;
            Q_EMIT changed();
        }
    });
}

void SystemControl::queryPactlVolume()
{
    runQuery(QStringLiteral("pactl"),
             {QStringLiteral("get-sink-volume"), QStringLiteral("@DEFAULT_SINK@")},
             [this](const QString &out) {
        static const QRegularExpression re(QStringLiteral("(\\d+)%"));
        const QRegularExpressionMatch match = re.match(out);
        if (!match.hasMatch()) {
            if (m_volumeAvailable) {
                m_volumeAvailable = false;
                Q_EMIT changed();
            }
            return;
        }
        const int vol = qBound(0, match.captured(1).toInt(), 100);
        runQuery(QStringLiteral("pactl"),
                 {QStringLiteral("get-sink-mute"), QStringLiteral("@DEFAULT_SINK@")},
                 [this, vol](const QString &muteOut) {
            const bool muted = muteOut.contains(QLatin1String("yes"));
            if (m_volume == vol && m_muted == muted && m_volumeAvailable)
                return;
            m_volume = vol;
            m_muted = muted;
            m_volumeAvailable = true;
            Q_EMIT changed();
        });
    });
}

void SystemControl::setVolume(int percent)
{
    percent = qBound(0, percent, 100);
    m_volume = percent;
    Q_EMIT changed();
    Q_EMIT osdRequested(QStringLiteral("volume"), m_volume, m_muted);
    if (m_volumeBackend == QLatin1String("wpctl"))
        runDetached(QStringLiteral("wpctl"),
                    {QStringLiteral("set-volume"), QStringLiteral("@DEFAULT_AUDIO_SINK@"),
                     QStringLiteral("%1%").arg(percent)});
    else if (m_volumeBackend == QLatin1String("pactl"))
        runDetached(QStringLiteral("pactl"),
                    {QStringLiteral("set-sink-volume"), QStringLiteral("@DEFAULT_SINK@"),
                     QStringLiteral("%1%").arg(percent)});
    QTimer::singleShot(250, this, &SystemControl::queryVolume);
}

void SystemControl::toggleMute()
{
    if (!m_volumeAvailable)
        return;
    const bool desired = !m_muted;
    m_muted = desired;
    Q_EMIT changed();
    Q_EMIT osdRequested(QStringLiteral("volume"), m_volume, m_muted);
    if (m_volumeBackend == QLatin1String("wpctl"))
        runDetached(QStringLiteral("wpctl"),
                    {QStringLiteral("set-mute"), QStringLiteral("@DEFAULT_AUDIO_SINK@"),
                     QStringLiteral("toggle")});
    else if (m_volumeBackend == QLatin1String("pactl"))
        runDetached(QStringLiteral("pactl"),
                    {QStringLiteral("set-sink-mute"), QStringLiteral("@DEFAULT_SINK@"),
                     QStringLiteral("toggle")});
    QTimer::singleShot(250, this, &SystemControl::queryVolume);
}

void SystemControl::queryColorScheme()
{
    const bool available =
        !QStandardPaths::findExecutable(QStringLiteral("plasma-apply-colorscheme")).isEmpty();
    const QString configDir = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    QSettings settings(configDir + QStringLiteral("/kdeglobals"), QSettings::IniFormat);
    settings.beginGroup(QStringLiteral("General"));
    const QString scheme = settings.value(QStringLiteral("ColorScheme")).toString();
    settings.endGroup();

    bool dark = m_darkMode;
    const QString lower = scheme.toLower();
    if (lower.contains(QLatin1String("dark")) || lower.contains(QLatin1String("black"))) {
        dark = true;
    } else if (lower.contains(QLatin1String("light")) || lower.contains(QLatin1String("white"))) {
        dark = false;
    } else {
        settings.beginGroup(QStringLiteral("Colors:Window"));
        const QString bg = settings.value(QStringLiteral("BackgroundNormal")).toString();
        settings.endGroup();
        const QStringList parts = bg.split(QLatin1Char(','), Qt::SkipEmptyParts);
        if (parts.size() >= 3) {
            bool ok = false;
            const int r = parts[0].trimmed().toInt(&ok);
            const int g = parts[1].trimmed().toInt();
            const int b = parts[2].trimmed().toInt();
            if (ok) {
                const double lum = 0.299 * r + 0.587 * g + 0.114 * b;
                dark = lum < 128.0;
            }
        }
    }
    if (m_colorSchemeAvailable == available && m_darkMode == dark)
        return;
    m_colorSchemeAvailable = available;
    m_darkMode = dark;
    Q_EMIT changed();
}

void SystemControl::setDarkMode(bool enabled)
{
    const QString tool = QStandardPaths::findExecutable(QStringLiteral("plasma-apply-colorscheme"));
    if (tool.isEmpty()) {
        qWarning() << "liteshell: plasma-apply-colorscheme not available";
        return;
    }
    runQuery(QStringLiteral("plasma-apply-colorscheme"), {QStringLiteral("--list")},
             [this, enabled](const QString &out) {
        QStringList schemes;
        for (const QString &raw : out.split(QLatin1Char('\n'))) {
            const QString line = raw.trimmed();
            if (line.isEmpty() || line.startsWith(QLatin1Char('-')))
                continue;
            const QStringList tokens = line.split(QLatin1Char(' '), Qt::SkipEmptyParts);
            if (!tokens.isEmpty() && !schemes.contains(tokens.first()))
                schemes.append(tokens.first());
        }
        const QString preferred = enabled ? QStringLiteral("BreezeDark")
                                          : QStringLiteral("BreezeLight");
        QString chosen;
        if (schemes.contains(preferred)) {
            chosen = preferred;
        } else {
            for (const QString &s : schemes) {
                const QString l = s.toLower();
                if (enabled && l.contains(QLatin1String("dark"))) {
                    chosen = s;
                    break;
                }
                if (!enabled && l.contains(QLatin1String("light"))) {
                    chosen = s;
                    break;
                }
            }
        }
        if (chosen.isEmpty())
            chosen = preferred;
        runDetached(QStringLiteral("plasma-apply-colorscheme"), {chosen});
        m_darkMode = enabled;
        Q_EMIT changed();
        QTimer::singleShot(800, this, &SystemControl::queryColorScheme);
    });
}

void SystemControl::toggleDarkMode()
{
    setDarkMode(!m_darkMode);
}

void SystemControl::queryBrightness()
{
    queryBrightnessPowerDevil();
}

void SystemControl::queryBrightnessPowerDevil()
{
    static const QString service = QStringLiteral("org.kde.Solid.PowerManagement");
    static const QString path =
        QStringLiteral("/org/kde/Solid/PowerManagement/Actions/BrightnessControl");
    static const QString iface =
        QStringLiteral("org.kde.Solid.PowerManagement.Actions.BrightnessControl");
    QDBusMessage msg = QDBusMessage::createMethodCall(
        service, path, iface, QStringLiteral("brightness"));
    auto *watcher = new QDBusPendingCallWatcher(
        QDBusConnection::sessionBus().asyncCall(msg, 1000), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this,
            [this, watcher](QDBusPendingCallWatcher *) {
        watcher->deleteLater();
        QDBusPendingReply<int> reply = *watcher;
        if (reply.isError()) {
            queryBrightnessFallback();
            return;
        }
        const int raw = reply.value();
        QDBusMessage maxMsg = QDBusMessage::createMethodCall(
            service, path, iface, QStringLiteral("brightnessMax"));
        auto *maxWatcher = new QDBusPendingCallWatcher(
            QDBusConnection::sessionBus().asyncCall(maxMsg, 1000), this);
        connect(maxWatcher, &QDBusPendingCallWatcher::finished, this,
                [this, maxWatcher, raw](QDBusPendingCallWatcher *) {
            maxWatcher->deleteLater();
            QDBusPendingReply<int> maxReply = *maxWatcher;
            const int maxValue = maxReply.isError() ? 0 : maxReply.value();
            if (maxValue <= 0) {
                queryBrightnessFallback();
                return;
            }
            const int percent = qBound(0, qRound(raw * 100.0 / maxValue), 100);
            const bool wasAvailable = m_brightnessAvailable;
            if (m_brightness == percent && m_brightnessBackend == QLatin1String("powerdevil")
                && wasAvailable && m_brightnessMax == maxValue)
                return;
            m_brightnessMax = maxValue;
            m_brightness = percent;
            m_brightnessBackend = QStringLiteral("powerdevil");
            m_brightnessAvailable = true;
            Q_EMIT changed();
        });
    });
}

void SystemControl::queryBrightnessFallback()
{
    if (!QStandardPaths::findExecutable(QStringLiteral("brightnessctl")).isEmpty()) {
        runQuery(QStringLiteral("brightnessctl"), {QStringLiteral("-m")},
                 [this](const QString &out) {
            static const QRegularExpression re(QStringLiteral("(\\d+)%"));
            const QRegularExpressionMatch match = re.match(out);
            if (match.hasMatch()) {
                const int percent = qBound(0, match.captured(1).toInt(), 100);
                const bool changed = m_brightness != percent
                    || m_brightnessBackend != QLatin1String("brightnessctl")
                    || !m_brightnessAvailable;
                m_brightness = percent;
                m_brightnessBackend = QStringLiteral("brightnessctl");
                m_brightnessAvailable = true;
                if (changed)
                    Q_EMIT this->changed();
            } else if (m_brightnessAvailable) {
                m_brightnessAvailable = false;
                m_brightnessBackend.clear();
                Q_EMIT changed();
            }
        });
        return;
    }
    queryBrightnessSysfs();
}

void SystemControl::queryBrightnessSysfs()
{
    const QDir base(QStringLiteral("/sys/class/backlight"));
    const QStringList entries = base.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    QString chosen;
    int chosenMax = 0;
    int chosenScore = 100;
    for (const QString &entry : entries) {
        QFile maxFile(base.filePath(entry + QStringLiteral("/max_brightness")));
        if (!maxFile.open(QIODevice::ReadOnly))
            continue;
        const int maxValue = QString::fromLatin1(maxFile.readAll()).trimmed().toInt();
        if (maxValue <= 0)
            continue;
        int score = 2;
        if (entry.startsWith(QLatin1String("intel_backlight")))
            score = 0;
        else if (entry.startsWith(QLatin1String("amdgpu_bl")))
            score = 1;
        else if (entry.startsWith(QLatin1String("acpi_video")))
            score = 3;
        if (chosen.isEmpty() || score < chosenScore) {
            chosen = entry;
            chosenMax = maxValue;
            chosenScore = score;
        }
    }
    if (chosen.isEmpty()) {
        if (m_brightnessAvailable) {
            m_brightnessAvailable = false;
            m_brightnessBackend.clear();
            Q_EMIT changed();
        }
        return;
    }
    const QString dir = base.filePath(chosen);
    int raw = 0;
    QFile actual(dir + QStringLiteral("/actual_brightness"));
    if (actual.open(QIODevice::ReadOnly))
        raw = QString::fromLatin1(actual.readAll()).trimmed().toInt();
    if (actual.error() != QFileDevice::NoError || raw < 0) {
        QFile current(dir + QStringLiteral("/brightness"));
        if (current.open(QIODevice::ReadOnly))
            raw = QString::fromLatin1(current.readAll()).trimmed().toInt();
    }
    const int percent = qBound(0, qRound(raw * 100.0 / chosenMax), 100);
    const bool isChanged = m_backlightName != chosen || m_backlightMax != chosenMax
        || m_brightness != percent || m_brightnessBackend != QLatin1String("sysfs")
        || !m_brightnessAvailable;
    m_backlightName = chosen;
    m_backlightMax = chosenMax;
    m_brightness = percent;
    m_brightnessBackend = QStringLiteral("sysfs");
    m_brightnessAvailable = true;
    if (isChanged)
        Q_EMIT changed();
}

bool SystemControl::writeBacklightSysfs(int raw)
{
    if (m_backlightName.isEmpty() || m_backlightMax <= 0)
        return false;
    raw = qBound(0, raw, m_backlightMax);
    QFile f(QStringLiteral("/sys/class/backlight/") + m_backlightName
            + QStringLiteral("/brightness"));
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    if (f.write(QByteArray::number(raw)) < 0)
        return false;
    f.close();
    return true;
}

bool SystemControl::writeBacklightLogind(int raw)
{
    if (m_backlightName.isEmpty())
        return false;
    QDBusMessage msg = QDBusMessage::createMethodCall(
        QStringLiteral("org.freedesktop.login1"),
        QStringLiteral("/org/freedesktop/login1/session/self"),
        QStringLiteral("org.freedesktop.login1.Session"),
        QStringLiteral("SetBrightness"));
    msg << QStringLiteral("backlight") << m_backlightName << uint(raw);
    const QDBusMessage reply = QDBusConnection::systemBus().call(msg, QDBus::Block, 800);
    return reply.type() == QDBusMessage::ReplyMessage;
}

void SystemControl::setBrightness(int percent)
{
    percent = qBound(0, percent, 100);
    if (m_brightness == percent)
        return;
    m_brightness = percent;
    Q_EMIT changed();
    Q_EMIT osdRequested(QStringLiteral("brightness"), m_brightness, false);
    if (m_brightnessBackend == QLatin1String("powerdevil")) {
        static const QString service = QStringLiteral("org.kde.Solid.PowerManagement");
        static const QString path =
            QStringLiteral("/org/kde/Solid/PowerManagement/Actions/BrightnessControl");
        static const QString iface =
            QStringLiteral("org.kde.Solid.PowerManagement.Actions.BrightnessControl");
        const int raw = qRound(m_brightness / 100.0 * m_brightnessMax);
        QDBusMessage msg = QDBusMessage::createMethodCall(
            service, path, iface, QStringLiteral("setBrightness"));
        msg << raw;
        QDBusConnection::sessionBus().asyncCall(msg, 1000);
    } else if (m_brightnessBackend == QLatin1String("brightnessctl")) {
        runDetached(QStringLiteral("brightnessctl"),
                    {QStringLiteral("set"), QStringLiteral("%1%").arg(m_brightness)});
    } else if (m_brightnessBackend == QLatin1String("sysfs")) {
        const int raw = qRound(m_brightness / 100.0 * m_backlightMax);
        if (!writeBacklightSysfs(raw) && !writeBacklightLogind(raw)) {
            qWarning() << "liteshell: cannot set backlight brightness";
            QTimer::singleShot(300, this, &SystemControl::queryBrightness);
        }
    }
    QTimer::singleShot(350, this, &SystemControl::queryBrightness);
}

void SystemControl::queryWifi()
{
    if (QStandardPaths::findExecutable(QStringLiteral("nmcli")).isEmpty()) {
        if (m_wifiAvailable) {
            m_wifiAvailable = false;
            Q_EMIT changed();
        }
        return;
    }
    runQuery(QStringLiteral("nmcli"), {QStringLiteral("radio"), QStringLiteral("wifi")},
             [this](const QString &out) {
        const QString lower = out.trimmed().toLower();
        if (lower != QLatin1String("enabled") && lower != QLatin1String("disabled")) {
            if (m_wifiAvailable) {
                m_wifiAvailable = false;
                Q_EMIT changed();
            }
            return;
        }
        const bool enabled = lower == QLatin1String("enabled");
        if (m_wifiAvailable && m_wifiEnabled == enabled)
            return;
        m_wifiAvailable = true;
        m_wifiEnabled = enabled;
        Q_EMIT changed();
    });
}

void SystemControl::setWifiEnabled(bool enabled)
{
    if (!m_wifiAvailable)
        return;
    m_wifiEnabled = enabled;
    Q_EMIT changed();
    runDetached(QStringLiteral("nmcli"),
                {QStringLiteral("radio"), QStringLiteral("wifi"),
                 enabled ? QStringLiteral("on") : QStringLiteral("off")});
    QTimer::singleShot(600, this, &SystemControl::queryWifi);
}

void SystemControl::queryBluetooth()
{
    if (QStandardPaths::findExecutable(QStringLiteral("bluetoothctl")).isEmpty()) {
        if (m_bluetoothAvailable) {
            m_bluetoothAvailable = false;
            Q_EMIT changed();
        }
        return;
    }
    runQuery(QStringLiteral("bluetoothctl"), {QStringLiteral("show")},
             [this](const QString &out) {
        static const QRegularExpression re(QStringLiteral("Powered:\\s*(yes|no)"));
        const QRegularExpressionMatch match = re.match(out);
        if (!match.hasMatch()) {
            if (m_bluetoothAvailable) {
                m_bluetoothAvailable = false;
                Q_EMIT changed();
            }
            return;
        }
        const bool enabled = match.captured(1) == QLatin1String("yes");
        if (m_bluetoothAvailable && m_bluetoothEnabled == enabled)
            return;
        m_bluetoothAvailable = true;
        m_bluetoothEnabled = enabled;
        Q_EMIT changed();
    });
}

void SystemControl::setBluetoothEnabled(bool enabled)
{
    if (!m_bluetoothAvailable)
        return;
    m_bluetoothEnabled = enabled;
    Q_EMIT changed();
    runDetached(QStringLiteral("bluetoothctl"),
                {QStringLiteral("power"),
                 enabled ? QStringLiteral("on") : QStringLiteral("off")});
    QTimer::singleShot(600, this, &SystemControl::queryBluetooth);
}

void SystemControl::openSettings()
{
    openSettingsSection(QString());
}

void SystemControl::openSettingsSection(const QString &module)
{
    const QStringList candidates = {
        QStringLiteral("systemsettings"),
        QStringLiteral("systemsettings6"),
        QStringLiteral("plasma-open-settings"),
        QStringLiteral("systemsettings5")
    };
    const QStringList args = module.isEmpty() ? QStringList() : QStringList{module};
    for (const QString &name : candidates) {
        const QString exe = QStandardPaths::findExecutable(name);
        if (!exe.isEmpty() && QProcess::startDetached(exe, args))
            return;
    }
    qWarning() << "liteshell: no KDE System Settings executable found";
}

void SystemControl::systemAction(const QString &action)
{
    const QString systemctl = QStandardPaths::findExecutable(QStringLiteral("systemctl"));
    if (!systemctl.isEmpty() && QProcess::startDetached(systemctl, {action}))
        return;
    const QString loginctl = QStandardPaths::findExecutable(QStringLiteral("loginctl"));
    if (loginctl.isEmpty())
        qWarning() << "liteshell: neither systemctl nor loginctl available for" << action;
    else
        QProcess::startDetached(loginctl, {action});
}

void SystemControl::suspend()
{
    systemAction(QStringLiteral("suspend"));
}

void SystemControl::reboot()
{
    systemAction(QStringLiteral("reboot"));
}

void SystemControl::powerOff()
{
    systemAction(QStringLiteral("poweroff"));
}
