#include "notifications.h"

#include <QDBusArgument>
#include <QDBusVariant>
#include <QDateTime>
#include <QDebug>
#include <QSettings>
#include <QTime>
#include <QVariant>

#include <utility>

namespace {

const QString kService = QStringLiteral("org.freedesktop.Notifications");
const QString kPath = QStringLiteral("/org/freedesktop/Notifications");
const QString kInterface = QStringLiteral("org.freedesktop.Notifications");

QVariantMap variantToMap(const QVariant &value)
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

QStringList variantToStringList(const QVariant &value)
{
    if (!value.isValid())
        return {};
    if (value.userType() == qMetaTypeId<QStringList>())
        return value.toStringList();
    if (value.userType() == qMetaTypeId<QDBusArgument>()) {
        const QDBusArgument &arg = qvariant_cast<QDBusArgument>(value);
        if (arg.currentSignature() != QLatin1String("as"))
            return {};
        return qdbus_cast<QStringList>(arg);
    }
    return value.toStringList();
}

const char kIntrospectXml[] =
    "<interface name=\"org.freedesktop.Notifications\">\n"
    "  <method name=\"GetCapabilities\">\n"
    "    <arg name=\"capabilities\" type=\"as\" direction=\"out\"/>\n"
    "  </method>\n"
    "  <method name=\"Notify\">\n"
    "    <arg name=\"app_name\" type=\"s\" direction=\"in\"/>\n"
    "    <arg name=\"replaces_id\" type=\"u\" direction=\"in\"/>\n"
    "    <arg name=\"app_icon\" type=\"s\" direction=\"in\"/>\n"
    "    <arg name=\"summary\" type=\"s\" direction=\"in\"/>\n"
    "    <arg name=\"body\" type=\"s\" direction=\"in\"/>\n"
    "    <arg name=\"actions\" type=\"as\" direction=\"in\"/>\n"
    "    <arg name=\"hints\" type=\"a{sv}\" direction=\"in\"/>\n"
    "    <arg name=\"expire_timeout\" type=\"i\" direction=\"in\"/>\n"
    "    <arg name=\"id\" type=\"u\" direction=\"out\"/>\n"
    "  </method>\n"
    "  <method name=\"CloseNotification\">\n"
    "    <arg name=\"id\" type=\"u\" direction=\"in\"/>\n"
    "  </method>\n"
    "  <method name=\"GetServerInformation\">\n"
    "    <arg name=\"name\" type=\"s\" direction=\"out\"/>\n"
    "    <arg name=\"vendor\" type=\"s\" direction=\"out\"/>\n"
    "    <arg name=\"version\" type=\"s\" direction=\"out\"/>\n"
    "    <arg name=\"spec_version\" type=\"s\" direction=\"out\"/>\n"
    "  </method>\n"
    "  <signal name=\"NotificationClosed\">\n"
    "    <arg name=\"id\" type=\"u\"/>\n"
    "    <arg name=\"reason\" type=\"u\"/>\n"
    "  </signal>\n"
    "  <signal name=\"ActionInvoked\">\n"
    "    <arg name=\"id\" type=\"u\"/>\n"
    "    <arg name=\"action_key\" type=\"s\"/>\n"
    "  </signal>\n"
    "</interface>\n";

} // namespace

NotificationServer::NotificationServer(QObject *parent)
    : QDBusVirtualObject(parent)
{
    QSettings settings(QStringLiteral("liteshell"), QStringLiteral("liteshell"));
    m_dnd = settings.value(QStringLiteral("doNotDisturb"), false).toBool();

    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.registerVirtualObject(kPath, this))
        qWarning() << "liteshell: cannot register notifications virtual object";

    connect(&m_toastTimer, &QTimer::timeout, this, &NotificationServer::onToastTimeout);
    m_toastTimer.setSingleShot(true);

    bus.connect(QStringLiteral("org.freedesktop.DBus"),
                QStringLiteral("/org/freedesktop/DBus"),
                QStringLiteral("org.freedesktop.DBus"),
                QStringLiteral("NameOwnerChanged"),
                this,
                SLOT(onNameOwnerChanged(QString,QString,QString)));

    m_retryTimer.setInterval(2000);
    connect(&m_retryTimer, &QTimer::timeout, this, &NotificationServer::tryRegister);
    m_retryTimer.start();
    tryRegister();
}

NotificationServer::~NotificationServer()
{
    QDBusConnection::sessionBus().unregisterObject(kPath);
}

void NotificationServer::tryRegister()
{
    if (m_registered)
        return;
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (bus.registerService(kService)) {
        m_registered = true;
        m_available = true;
        Q_EMIT changed();
    }
}

void NotificationServer::onNameOwnerChanged(const QString &name,
                                            const QString &oldOwner,
                                            const QString &newOwner)
{
    Q_UNUSED(oldOwner);
    if (name != kService)
        return;
    if (newOwner.isEmpty() && m_registered) {
        m_registered = false;
        m_available = false;
        Q_EMIT changed();
    }
}

void NotificationServer::onToastTimeout()
{
    if (!m_hasToast)
        return;
    const int id = m_toast.value(QStringLiteral("id")).toInt();
    m_hasToast = false;
    m_toast.clear();
    Q_EMIT toastChanged();
    if (id > 0)
        notifyClosed(id, 1);
}

void NotificationServer::setDoNotDisturb(bool enabled)
{
    if (m_dnd == enabled)
        return;
    m_dnd = enabled;
    QSettings settings(QStringLiteral("liteshell"), QStringLiteral("liteshell"));
    settings.setValue(QStringLiteral("doNotDisturb"), enabled);
    settings.sync();
    if (enabled && m_hasToast) {
        m_hasToast = false;
        m_toast.clear();
        Q_EMIT toastChanged();
    }
    Q_EMIT changed();
}

QString NotificationServer::introspect(const QString &path) const
{
    if (path != kPath && !path.startsWith(kPath + QLatin1Char('/')))
        return QStringLiteral("<node/>");
    return QStringLiteral("<node>\n") + QString::fromLatin1(kIntrospectXml)
        + QStringLiteral("</node>\n");
}

void NotificationServer::notifyClosed(int id, int reason)
{
    QDBusMessage sig = QDBusMessage::createSignal(kPath, kInterface,
                                                  QStringLiteral("NotificationClosed"));
    sig << uint(id) << uint(reason);
    QDBusConnection::sessionBus().send(sig);
}

void NotificationServer::actionInvoked(int id, const QString &key)
{
    QDBusMessage sig = QDBusMessage::createSignal(kPath, kInterface,
                                                  QStringLiteral("ActionInvoked"));
    sig << uint(id) << key;
    QDBusConnection::sessionBus().send(sig);
}

bool NotificationServer::handleMessage(const QDBusMessage &message,
                                       const QDBusConnection &connection)
{
    if (message.type() != QDBusMessage::MethodCallMessage)
        return false;
    const QString member = message.member();
    const QString iface = message.interface();
    auto sendError = [&connection, &message](const QString &text) {
        connection.send(message.createErrorReply(QDBusError::NotSupported, text));
    };

    if (member == QLatin1String("Introspect")) {
        QDBusMessage reply = message.createReply(QVariant(introspect(kPath)));
        connection.send(reply);
        return true;
    }

    if (iface == QLatin1String("org.freedesktop.DBus.Properties")) {
        const QVariantList args = message.arguments();
        if (args.size() < 2) {
            sendError(QStringLiteral("Bad property request"));
            return true;
        }
        const QString propIface = args.at(0).toString();
        const QString prop = args.at(1).toString();
        Q_UNUSED(propIface);
        if (member == QLatin1String("Get")) {
            // The notifications interface currently has no properties.
            sendError(QStringLiteral("Unknown property"));
            return true;
        }
        if (member == QLatin1String("GetAll")) {
            QDBusMessage reply = message.createReply();
            reply << QVariantMap();
            connection.send(reply);
            return true;
        }
        sendError(QStringLiteral("Unknown property method"));
        return true;
    }

    if (iface != kInterface && !iface.isEmpty()) {
        sendError(QStringLiteral("Unknown interface"));
        return true;
    }

    if (member == QLatin1String("GetCapabilities")) {
        QDBusMessage reply = message.createReply();
        reply << QStringList{QStringLiteral("actions"), QStringLiteral("body"),
                             QStringLiteral("body-markup"), QStringLiteral("icon-static")};
        connection.send(reply);
        return true;
    }

    if (member == QLatin1String("GetServerInformation")) {
        QDBusMessage reply = message.createReply();
        reply << QStringLiteral("liteshell") << QStringLiteral("LiteShell")
              << QStringLiteral("1.0") << QStringLiteral("1.2");
        connection.send(reply);
        return true;
    }

    if (member == QLatin1String("CloseNotification")) {
        const QVariantList args = message.arguments();
        const int id = args.isEmpty() ? 0 : args.at(0).toInt();
        for (int i = 0; i < m_history.size(); ++i) {
            if (m_history.at(i).toMap().value(QStringLiteral("id")).toInt() == id) {
                m_history.removeAt(i);
                break;
            }
        }
        if (m_hasToast && m_toast.value(QStringLiteral("id")).toInt() == id) {
            m_hasToast = false;
            m_toast.clear();
            Q_EMIT toastChanged();
        }
        notifyClosed(id, 3);
        Q_EMIT changed();
        connection.send(message.createReply());
        return true;
    }

    if (member == QLatin1String("Notify")) {
        const QVariantList args = message.arguments();
        if (args.size() < 8) {
            sendError(QStringLiteral("Notify requires 8 arguments"));
            return true;
        }
        const QString appName = args.at(0).toString();
        const int replacesId = args.at(1).toInt();
        const QString appIcon = args.at(2).toString();
        const QString summary = args.at(3).toString();
        const QString body = args.at(4).toString();
        const QStringList rawActions = variantToStringList(args.at(5));
        const QVariantMap hints = variantToMap(args.at(6));
        const int expireTimeout = args.at(7).toInt();

        int id = replacesId;
        bool replacing = false;
        if (id > 0) {
            for (int i = 0; i < m_history.size(); ++i) {
                if (m_history.at(i).toMap().value(QStringLiteral("id")).toInt() == id) {
                    m_history.removeAt(i);
                    replacing = true;
                    break;
                }
            }
        }
        if (id <= 0) {
            id = m_nextId++;
            if (m_nextId > 1000000000)
                m_nextId = 1;
        }
        Q_UNUSED(replacing);

        int urgency = 1;
        if (hints.contains(QStringLiteral("urgency"))) {
            const QVariant uv = hints.value(QStringLiteral("urgency"));
            urgency = uv.toInt();
            if (urgency < 0 || urgency > 2)
                urgency = 1;
        }
        QString icon = appIcon;
        if (icon.isEmpty())
            icon = hints.value(QStringLiteral("image_path")).toString();
        if (icon.isEmpty())
            icon = hints.value(QStringLiteral("desktop-entry")).toString();
        if (icon.isEmpty())
            icon = QStringLiteral("application-x-executable");

        QVariantList actions;
        for (int i = 0; i + 1 < rawActions.size(); i += 2) {
            QVariantMap a;
            a.insert(QStringLiteral("key"), rawActions.at(i));
            a.insert(QStringLiteral("label"), rawActions.at(i + 1));
            actions.append(a);
        }

        QVariantMap entry;
        entry.insert(QStringLiteral("id"), id);
        entry.insert(QStringLiteral("appName"), appName);
        entry.insert(QStringLiteral("summary"), summary);
        entry.insert(QStringLiteral("body"), body);
        entry.insert(QStringLiteral("icon"), icon);
        entry.insert(QStringLiteral("time"),
                     QTime::currentTime().toString(QStringLiteral("HH:mm")));
        entry.insert(QStringLiteral("urgency"), urgency);
        entry.insert(QStringLiteral("actions"), actions);

        m_history.prepend(entry);
        while (m_history.size() > 100)
            m_history.removeLast();

        if (!m_dnd) {
            m_toast = entry;
            m_hasToast = true;
            int timeout = expireTimeout;
            if (timeout < 0)
                timeout = 5000;
            if (timeout > 0)
                m_toastTimer.start(qBound(1500, timeout, 15000));
            else
                m_toastTimer.stop();
            Q_EMIT toastChanged();
        }
        Q_EMIT changed();

        QDBusMessage reply = message.createReply();
        reply << QVariant::fromValue(uint(id));
        connection.send(reply);
        return true;
    }

    sendError(QStringLiteral("Unknown method"));
    return true;
}

void NotificationServer::dismissToast()
{
    if (!m_hasToast)
        return;
    m_toastTimer.stop();
    m_hasToast = false;
    m_toast.clear();
    Q_EMIT toastChanged();
}

void NotificationServer::invokeAction(int id, const QString &key)
{
    actionInvoked(id, key);
    if (m_hasToast && m_toast.value(QStringLiteral("id")).toInt() == id)
        dismissToast();
}

void NotificationServer::invokeDefault(int id)
{
    invokeAction(id, QStringLiteral("default"));
}

void NotificationServer::removeNotification(int id)
{
    bool found = false;
    for (int i = 0; i < m_history.size(); ++i) {
        if (m_history.at(i).toMap().value(QStringLiteral("id")).toInt() == id) {
            m_history.removeAt(i);
            found = true;
            break;
        }
    }
    if (m_hasToast && m_toast.value(QStringLiteral("id")).toInt() == id) {
        m_toastTimer.stop();
        m_hasToast = false;
        m_toast.clear();
        Q_EMIT toastChanged();
    }
    if (found) {
        notifyClosed(id, 2);
        Q_EMIT changed();
    }
}

void NotificationServer::clearHistory()
{
    for (const QVariant &v : std::as_const(m_history)) {
        const int id = v.toMap().value(QStringLiteral("id")).toInt();
        if (id > 0)
            notifyClosed(id, 2);
    }
    m_history.clear();
    if (m_hasToast) {
        m_toastTimer.stop();
        m_hasToast = false;
        m_toast.clear();
        Q_EMIT toastChanged();
    }
    Q_EMIT changed();
}
