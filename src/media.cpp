#include "media.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QTimer>

namespace {
const QString kMprisPrefix = QStringLiteral("org.mpris.MediaPlayer2.");
const QString kMprisPath = QStringLiteral("/org/mpris/MediaPlayer2");
const QString kMprisPlayer = QStringLiteral("org.mpris.MediaPlayer2.Player");
const QString kProps = QStringLiteral("org.freedesktop.DBus.Properties");
} // namespace

MprisSignalWatcher::MprisSignalWatcher(const QString &service, QObject *parent)
    : QObject(parent)
    , m_service(service)
{
    QDBusConnection::sessionBus().connect(
        service, kMprisPath, kProps, QStringLiteral("PropertiesChanged"),
        this, SLOT(onPropertiesChanged(QString,QVariantMap,QStringList)));
}

void MprisSignalWatcher::onPropertiesChanged(const QString &interface,
                                             const QVariantMap &changed,
                                             const QStringList &invalidated)
{
    Q_UNUSED(invalidated);
    if (interface == kMprisPlayer)
        Q_EMIT playerPropertiesChanged(m_service, changed);
}

MediaController::MediaController(QObject *parent)
    : QObject(parent)
{
    QDBusConnection::sessionBus().connect(
        QStringLiteral("org.freedesktop.DBus"),
        QStringLiteral("/org/freedesktop/DBus"),
        QStringLiteral("org.freedesktop.DBus"),
        QStringLiteral("NameOwnerChanged"),
        this, SLOT(onNameOwnerChanged(QString,QString,QString)));
    scanExisting();
}

QVariantMap MediaController::variantToMap(const QVariant &value)
{
    if (!value.isValid())
        return {};
    if (value.userType() == qMetaTypeId<QVariantMap>())
        return value.toMap();
    if (value.userType() == qMetaTypeId<QDBusArgument>()) {
        const QDBusArgument &arg = qvariant_cast<QDBusArgument>(value);
        if (arg.currentSignature() != QLatin1String("a{sv}"))
            return {};
        return qdbus_cast<QVariantMap>(arg);
    }
    return value.toMap();
}

QStringList MediaController::variantToStringList(const QVariant &value)
{
    if (!value.isValid())
        return {};
    if (value.userType() == qMetaTypeId<QStringList>())
        return value.toStringList();
    if (value.userType() == qMetaTypeId<QDBusArgument>()) {
        const QDBusArgument &arg = qvariant_cast<QDBusArgument>(value);
        if (arg.currentSignature() == QLatin1String("as"))
            return qdbus_cast<QStringList>(arg);
        if (arg.currentSignature() == QLatin1String("s")) {
            QString s;
            arg >> s;
            return s.isEmpty() ? QStringList() : QStringList{s};
        }
        return {};
    }
    const QString s = value.toString();
    return s.isEmpty() ? QStringList() : QStringList{s};
}

void MediaController::scanExisting()
{
    QDBusMessage msg = QDBusMessage::createMethodCall(
        QStringLiteral("org.freedesktop.DBus"),
        QStringLiteral("/org/freedesktop/DBus"),
        QStringLiteral("org.freedesktop.DBus"),
        QStringLiteral("ListNames"));
    const QDBusMessage reply = QDBusConnection::sessionBus().call(msg, QDBus::Block, 800);
    if (reply.type() == QDBusMessage::ReplyMessage && !reply.arguments().isEmpty()) {
        const QStringList names = reply.arguments().at(0).toStringList();
        for (const QString &name : names) {
            if (name.startsWith(kMprisPrefix))
                onServiceRegistered(name);
        }
    }
    refreshSelection();
}

void MediaController::onNameOwnerChanged(const QString &name, const QString &oldOwner,
                                         const QString &newOwner)
{
    Q_UNUSED(oldOwner);
    if (!name.startsWith(kMprisPrefix))
        return;
    if (newOwner.isEmpty())
        onServiceUnregistered(name);
    else
        onServiceRegistered(name);
}

void MediaController::onServiceRegistered(const QString &service)
{
    if (!service.startsWith(kMprisPrefix) || m_watchers.contains(service))
        return;
    auto *watcher = new MprisSignalWatcher(service, this);
    connect(watcher, &MprisSignalWatcher::playerPropertiesChanged,
            this, &MediaController::onPlayerPropertiesChanged);
    m_watchers.insert(service, watcher);
    fetchProps(service);
    refreshSelection();
}

void MediaController::onServiceUnregistered(const QString &service)
{
    if (auto *watcher = m_watchers.take(service)) {
        QDBusConnection::sessionBus().disconnect(
            service, kMprisPath, kProps, QStringLiteral("PropertiesChanged"),
            watcher, SLOT(onPropertiesChanged(QString,QVariantMap,QStringList)));
        watcher->deleteLater();
    }
    m_props.remove(service);
    if (m_activeService == service)
        m_activeService.clear();
    refreshSelection();
}

void MediaController::fetchProps(const QString &service)
{
    QDBusMessage msg = QDBusMessage::createMethodCall(
        service, kMprisPath, kProps, QStringLiteral("GetAll"));
    msg << kMprisPlayer;
    const QDBusMessage reply = QDBusConnection::sessionBus().call(msg, QDBus::Block, 600);
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty()) {
        m_props.remove(service);
        return;
    }
    const QVariantMap props = variantToMap(reply.arguments().at(0));
    if (props.isEmpty()) {
        m_props.remove(service);
        return;
    }
    m_props.insert(service, props);
}

void MediaController::onPlayerPropertiesChanged(const QString &service,
                                                const QVariantMap &changed)
{
    Q_UNUSED(changed);
    fetchProps(service);
    refreshSelection();
}

void MediaController::refreshSelection()
{
    // Drop dead players' cached data if fetch failed.
    for (auto it = m_props.begin(); it != m_props.end();) {
        if (!m_watchers.contains(it.key()))
            it = m_props.erase(it);
        else
            ++it;
    }

    QString chosen;
    if (!m_activeService.isEmpty() && m_props.contains(m_activeService)) {
        const QString st = m_props.value(m_activeService)
            .value(QStringLiteral("PlaybackStatus")).toString();
        if (st == QLatin1String("Playing"))
            chosen = m_activeService;
    }
    if (chosen.isEmpty()) {
        for (auto it = m_props.constBegin(); it != m_props.constEnd(); ++it) {
            if (it.value().value(QStringLiteral("PlaybackStatus")).toString()
                    == QLatin1String("Playing")) {
                chosen = it.key();
                break;
            }
        }
    }
    if (chosen.isEmpty() && !m_activeService.isEmpty()
        && m_props.contains(m_activeService))
        chosen = m_activeService;
    if (chosen.isEmpty() && !m_props.isEmpty())
        chosen = m_props.constBegin().key();
    m_activeService = chosen;

    bool hasPlayer = false;
    QString title;
    QString artist;
    QString status;
    bool playing = false;
    bool canPrev = false;
    bool canNext = false;

    if (!m_activeService.isEmpty() && m_props.contains(m_activeService)) {
        const QVariantMap props = m_props.value(m_activeService);
        hasPlayer = true;
        status = props.value(QStringLiteral("PlaybackStatus")).toString();
        playing = status == QLatin1String("Playing");
        canPrev = props.value(QStringLiteral("CanGoPrevious")).toBool();
        canNext = props.value(QStringLiteral("CanGoNext")).toBool();
        const QVariantMap meta = variantToMap(props.value(QStringLiteral("Metadata")));
        title = meta.value(QStringLiteral("xesam:title")).toString();
        artist = variantToStringList(meta.value(QStringLiteral("xesam:artist")))
                     .join(QStringLiteral(", "));
        if (title.isEmpty())
            title = QStringLiteral("Unknown track");
    }

    const bool isChanged = hasPlayer != m_hasPlayer || title != m_title
        || artist != m_artist || status != m_playbackStatus
        || playing != m_playing || canPrev != m_canGoPrevious
        || canNext != m_canGoNext;
    m_hasPlayer = hasPlayer;
    m_title = title;
    m_artist = artist;
    m_playbackStatus = status;
    m_playing = playing;
    m_canGoPrevious = canPrev;
    m_canGoNext = canNext;
    if (isChanged)
        Q_EMIT changed();
}

void MediaController::callPlayer(const QString &method)
{
    if (m_activeService.isEmpty())
        return;
    QDBusMessage msg = QDBusMessage::createMethodCall(
        m_activeService, kMprisPath, kMprisPlayer, method);
    QDBusConnection::sessionBus().asyncCall(msg, 800);
    QTimer::singleShot(250, this, [this]() {
        if (!m_activeService.isEmpty())
            fetchProps(m_activeService);
        refreshSelection();
    });
}

void MediaController::playPause()
{
    callPlayer(QStringLiteral("PlayPause"));
}

void MediaController::next()
{
    callPlayer(QStringLiteral("Next"));
}

void MediaController::previous()
{
    callPlayer(QStringLiteral("Previous"));
}
