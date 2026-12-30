#include "power.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusVariant>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QStandardPaths>
#include <QTimer>

namespace {

QString readText(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    return QString::fromLatin1(f.readAll()).trimmed();
}

QVariantMap variantToMap(const QVariant &value)
{
    if (!value.isValid())
        return {};
    if (value.userType() == qMetaTypeId<QVariantMap>())
        return value.toMap();
    if (value.canConvert<QDBusArgument>()) {
        const QDBusArgument &arg = qvariant_cast<QDBusArgument>(value);
        if (arg.currentSignature() != QLatin1String("a{sv}"))
            return {};
        QVariantMap map;
        arg >> map;
        return map;
    }
    return value.toMap();
}

} // namespace

PowerManager::PowerManager(QObject *parent)
    : QObject(parent)
{
    auto *timer = new QTimer(this);
    timer->setInterval(10000);
    connect(timer, &QTimer::timeout, this, &PowerManager::refresh);
    timer->start();
    refresh();
}

void PowerManager::refresh()
{
    refreshBattery();
    refreshProfiles();
}

void PowerManager::refreshBattery()
{
    bool available = false;
    bool charging = false;
    bool acOnline = false;
    bool sawAc = false;
    double weightedCapacity = 0.0;
    double weightSum = 0.0;
    int fallbackSum = 0;
    int fallbackCount = 0;

    const QDir base(QStringLiteral("/sys/class/power_supply"));
    const QStringList entries = base.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &entry : entries) {
        const QString dir = base.filePath(entry);
        const QString type = readText(dir + QStringLiteral("/type"));
        if (type == QLatin1String("Mains") || type == QLatin1String("USB")
            || type == QLatin1String("USB_C")) {
            if (QFile::exists(dir + QStringLiteral("/online"))) {
                sawAc = true;
                if (readText(dir + QStringLiteral("/online")) == QLatin1String("1"))
                    acOnline = true;
            }
            continue;
        }
        if (type != QLatin1String("Battery"))
            continue;
        const QString capText = readText(dir + QStringLiteral("/capacity"));
        if (capText.isEmpty())
            continue;
        bool ok = false;
        const int cap = qBound(0, capText.toInt(&ok), 100);
        if (!ok)
            continue;
        available = true;
        const QString status = readText(dir + QStringLiteral("/status"));
        if (status == QLatin1String("Charging") || status == QLatin1String("Full"))
            charging = true;
        double weight = 1.0;
        const QString energyFull = readText(dir + QStringLiteral("/energy_full"));
        const QString chargeFull = readText(dir + QStringLiteral("/charge_full"));
        if (!energyFull.isEmpty())
            weight = energyFull.toDouble();
        else if (!chargeFull.isEmpty())
            weight = chargeFull.toDouble();
        if (weight <= 0.0)
            weight = 1.0;
        weightedCapacity += cap * weight;
        weightSum += weight;
        fallbackSum += cap;
        ++fallbackCount;
    }

    int percent = 0;
    if (weightSum > 0.0)
        percent = qRound(weightedCapacity / weightSum);
    else if (fallbackCount > 0)
        percent = qRound(double(fallbackSum) / fallbackCount);

    const bool onBattery = available && !charging && sawAc && !acOnline;
    if (m_batteryAvailable == available
        && m_batteryPercent == percent
        && m_charging == charging
        && m_onBattery == onBattery)
        return;
    m_batteryAvailable = available;
    m_batteryPercent = percent;
    m_charging = charging;
    m_onBattery = onBattery;
    Q_EMIT changed();
}

void PowerManager::refreshProfiles()
{
    QString active;
    QStringList profiles;
    bool available = false;

    QDBusMessage msg = QDBusMessage::createMethodCall(
        QStringLiteral("net.hadess.PowerProfiles"),
        QStringLiteral("/net/hadess/PowerProfiles"),
        QStringLiteral("org.freedesktop.DBus.Properties"),
        QStringLiteral("GetAll"));
    msg << QStringLiteral("net.hadess.PowerProfiles");
    const QDBusMessage reply = QDBusConnection::sessionBus().call(msg, QDBus::Block, 500);
    if (reply.type() == QDBusMessage::ReplyMessage && !reply.arguments().isEmpty()) {
        const QVariantMap props = variantToMap(reply.arguments().at(0));
        active = props.value(QStringLiteral("ActiveProfile")).toString();
        const QVariant profilesVar = props.value(QStringLiteral("Profiles"));
        if (profilesVar.isValid()) {
            QList<QVariantMap> entries;
            if (profilesVar.userType() == qMetaTypeId<QDBusArgument>()) {
                const QDBusArgument &outer = qvariant_cast<QDBusArgument>(profilesVar);
                if (outer.currentSignature() == QLatin1String("aa{sv}")) {
                    const QList<QVariantMap> parsed =
                        qdbus_cast<QList<QVariantMap>>(outer);
                    entries = parsed;
                }
            } else {
                const QVariantList list = profilesVar.toList();
                for (const QVariant &v : list)
                    entries.append(v.toMap());
            }
            for (const QVariantMap &entry : entries) {
                const QString name = entry.value(QStringLiteral("Profile")).toString();
                if (!name.isEmpty() && !profiles.contains(name))
                    profiles.append(name);
            }
        }
        available = !profiles.isEmpty() || !active.isEmpty();
    }

    if (!available) {
        const QString exe = QStandardPaths::findExecutable(QStringLiteral("powerprofilesctl"));
        if (!exe.isEmpty()) {
            QProcess p;
            p.start(exe, {QStringLiteral("list")});
            if (p.waitForFinished(600)) {
                const QString out = QString::fromUtf8(p.readAllStandardOutput());
                for (const QString &raw : out.split(QLatin1Char('\n'))) {
                    QString line = raw.trimmed();
                    if (line.endsWith(QLatin1Char(':')))
                        line.chop(1);
                    if (line.isEmpty())
                        continue;
                    if (line.startsWith(QLatin1Char('*'))) {
                        line = line.mid(1).trimmed();
                        active = line;
                    }
                    if (line == QLatin1String("power-saver")
                        || line == QLatin1String("balanced")
                        || line == QLatin1String("performance")) {
                        if (!profiles.contains(line))
                            profiles.append(line);
                    }
                }
                p.start(exe, {QStringLiteral("get")});
                if (p.waitForFinished(400)) {
                    const QString cur = QString::fromUtf8(p.readAllStandardOutput()).trimmed();
                    if (!cur.isEmpty())
                        active = cur;
                }
                available = !profiles.isEmpty();
            }
        }
    }

    if (m_profilesAvailable == available && m_profile == active && m_profiles == profiles)
        return;
    m_profilesAvailable = available;
    m_profile = active;
    m_profiles = profiles;
    Q_EMIT changed();
}

void PowerManager::setProfile(const QString &profile)
{
    if (profile.isEmpty() || !m_profiles.contains(profile))
        return;
    QDBusMessage msg = QDBusMessage::createMethodCall(
        QStringLiteral("net.hadess.PowerProfiles"),
        QStringLiteral("/net/hadess/PowerProfiles"),
        QStringLiteral("org.freedesktop.DBus.Properties"),
        QStringLiteral("Set"));
    msg << QStringLiteral("net.hadess.PowerProfiles")
        << QStringLiteral("ActiveProfile")
        << QVariant::fromValue(QDBusVariant(profile));
    const QDBusMessage reply = QDBusConnection::sessionBus().call(msg, QDBus::Block, 800);
    if (reply.type() != QDBusMessage::ReplyMessage) {
        const QString exe = QStandardPaths::findExecutable(QStringLiteral("powerprofilesctl"));
        if (!exe.isEmpty())
            QProcess::startDetached(exe, {QStringLiteral("set"), profile});
    }
    m_profile = profile;
    Q_EMIT changed();
    QTimer::singleShot(300, this, &PowerManager::refresh);
}
