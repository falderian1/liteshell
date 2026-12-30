#include "tray.h"

#include <QDBusArgument>
#include <QDBusError>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusPendingCall>
#include <QDBusVariant>
#include <QDebug>
#include <QFile>
#include <QImage>
#include <QStandardPaths>
#include <QTimer>
#include <QVariant>

#include <utility>

namespace {

const QString kService = QStringLiteral("org.kde.StatusNotifierWatcher");
const QString kPath = QStringLiteral("/StatusNotifierWatcher");
const QString kInterface = QStringLiteral("org.kde.StatusNotifierWatcher");
const QString kItemInterface = QStringLiteral("org.kde.StatusNotifierItem");
const QString kMenuInterface = QStringLiteral("com.canonical.dbusmenu");

void splitItemKey(const QString &key, QString *service, QString *path)
{
    const int slash = key.indexOf(QLatin1Char('/'));
    if (slash < 0) {
        *service = key;
        *path = QStringLiteral("/StatusNotifierItem");
    } else {
        *service = key.left(slash);
        *path = key.mid(slash);
        if (path->isEmpty())
            *path = QStringLiteral("/StatusNotifierItem");
    }
}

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

QImage decodePixmaps(const QVariant &value)
{
    if (!value.isValid())
        return {};
    if (value.userType() != qMetaTypeId<QDBusArgument>())
        return {};
    const QDBusArgument &arg = qvariant_cast<QDBusArgument>(value);
    if (!arg.currentSignature().startsWith(QLatin1String("a(")))
        return {};
    QImage best;
    int bestScore = 1 << 30;
    arg.beginArray();
    while (!arg.atEnd()) {
        arg.beginStructure();
        int w = 0;
        int h = 0;
        QByteArray data;
        arg >> w >> h >> data;
        arg.endStructure();
        if (w <= 0 || h <= 0 || data.size() < w * h * 4)
            continue;
        QImage img(w, h, QImage::Format_ARGB32);
        if (img.isNull())
            continue;
        for (int y = 0; y < h; ++y) {
            QRgb *line = reinterpret_cast<QRgb *>(img.scanLine(y));
            const uchar *src = reinterpret_cast<const uchar *>(data.constData()) + y * w * 4;
            for (int x = 0; x < w; ++x) {
                const int a = src[x * 4];
                const int r = src[x * 4 + 1];
                const int g = src[x * 4 + 2];
                const int b = src[x * 4 + 3];
                line[x] = qRgba(r, g, b, a);
            }
        }
        const int maxDim = qMax(w, h);
        const int score = qAbs(maxDim - 24) + (maxDim > 64 ? 1000 : 0);
        if (best.isNull() || score < bestScore) {
            best = img;
            bestScore = score;
        }
    }
    arg.endArray();
    return best;
}

const char kIntrospectXml[] =
    "<interface name=\"org.kde.StatusNotifierWatcher\">\n"
    "  <method name=\"RegisterStatusNotifierItem\">\n"
    "    <arg name=\"service\" type=\"s\" direction=\"in\"/>\n"
    "  </method>\n"
    "  <method name=\"RegisterStatusNotifierHost\">\n"
    "    <arg name=\"service\" type=\"s\" direction=\"in\"/>\n"
    "  </method>\n"
    "  <property name=\"RegisteredStatusNotifierItems\" type=\"as\" access=\"read\"/>\n"
    "  <property name=\"IsStatusNotifierHostRegistered\" type=\"b\" access=\"read\"/>\n"
    "  <property name=\"ProtocolVersion\" type=\"i\" access=\"read\"/>\n"
    "  <signal name=\"StatusNotifierItemRegistered\">\n"
    "    <arg type=\"s\"/>\n"
    "  </signal>\n"
    "  <signal name=\"StatusNotifierItemUnregistered\">\n"
    "    <arg type=\"s\"/>\n"
    "  </signal>\n"
    "  <signal name=\"StatusNotifierHostRegistered\"/>\n"
    "</interface>\n";

} // namespace

// ------------------------------------------------------------ TrayBridge

TrayBridge::TrayBridge(SystemTray *tray, const QString &service,
                       const QString &path, QObject *parent)
    : QObject(parent)
    , m_tray(tray)
    , m_service(service)
    , m_path(path)
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    bus.connect(service, path, QStringLiteral("org.freedesktop.DBus.Properties"),
                QStringLiteral("PropertiesChanged"), this,
                SLOT(onPropertiesChanged(QString,QVariantMap,QStringList)));
    bus.connect(service, path, kItemInterface, QStringLiteral("NewIcon"),
                this, SLOT(onNewIcon()));
    bus.connect(service, path, kItemInterface, QStringLiteral("NewAttentionIcon"),
                this, SLOT(onNewAttentionIcon()));
    bus.connect(service, path, kItemInterface, QStringLiteral("NewOverlayIcon"),
                this, SLOT(onNewOverlayIcon()));
    bus.connect(service, path, kItemInterface, QStringLiteral("NewStatus"),
                this, SLOT(onNewStatus(QString)));
    bus.connect(service, path, kItemInterface, QStringLiteral("NewTitle"),
                this, SLOT(onNewTitle()));
    bus.connect(service, path, kItemInterface, QStringLiteral("NewToolTip"),
                this, SLOT(onNewToolTip()));
}

void TrayBridge::onPropertiesChanged(const QString &interface,
                                     const QVariantMap &changed,
                                     const QStringList &invalidated)
{
    Q_UNUSED(interface);
    Q_UNUSED(changed);
    Q_UNUSED(invalidated);
    if (m_tray)
        m_tray->refreshItem(m_service);
}

void TrayBridge::onNewIcon()
{
    if (m_tray)
        m_tray->refreshItem(m_service);
}

void TrayBridge::onNewAttentionIcon()
{
    if (m_tray)
        m_tray->refreshItem(m_service);
}

void TrayBridge::onNewOverlayIcon()
{
    if (m_tray)
        m_tray->refreshItem(m_service);
}

void TrayBridge::onNewStatus(const QString &status)
{
    Q_UNUSED(status);
    if (m_tray)
        m_tray->refreshItem(m_service);
}

void TrayBridge::onNewTitle()
{
    if (m_tray)
        m_tray->refreshItem(m_service);
}

void TrayBridge::onNewToolTip()
{
    if (m_tray)
        m_tray->refreshItem(m_service);
}

// ------------------------------------------------------ TrayIconProvider

TrayIconProvider::TrayIconProvider(SystemTray *tray)
    : QQuickImageProvider(QQuickImageProvider::Image)
    , m_tray(tray)
{
}

QImage TrayIconProvider::requestImage(const QString &id, QSize *size,
                                      const QSize &requestedSize)
{
    QImage img = m_tray ? m_tray->iconFor(id) : QImage();
    if (!img.isNull() && requestedSize.isValid() && !requestedSize.isEmpty()
        && img.size() != requestedSize) {
        img = img.scaled(requestedSize, Qt::KeepAspectRatio,
                         Qt::SmoothTransformation);
    }
    if (size)
        *size = img.size();
    return img;
}

// ------------------------------------------------------------ SystemTray

SystemTray::SystemTray(QObject *parent)
    : QDBusVirtualObject(parent)
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.registerVirtualObject(kPath, this))
        qWarning() << "liteshell: cannot register StatusNotifierWatcher virtual object";
    bus.connect(QStringLiteral("org.freedesktop.DBus"),
                QStringLiteral("/org/freedesktop/DBus"),
                QStringLiteral("org.freedesktop.DBus"),
                QStringLiteral("NameOwnerChanged"),
                this, SLOT(onNameOwnerChanged(QString,QString,QString)));

    m_retryTimer.setInterval(2000);
    connect(&m_retryTimer, &QTimer::timeout, this, &SystemTray::tryRegister);
    m_retryTimer.start();
    tryRegister();
}

SystemTray::~SystemTray()
{
    for (TrayBridge *bridge : std::as_const(m_bridges))
        delete bridge;
    m_bridges.clear();
    QDBusConnection::sessionBus().unregisterObject(kPath);
}

void SystemTray::tryRegister()
{
    if (m_registered || m_clientMode)
        return;
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (bus.registerService(kService)) {
        m_registered = true;
        m_clientMode = false;
        m_watcherAvailable = true;
        qInfo().noquote() << "[tray] registered StatusNotifierWatcher on" << bus.name()
                          << "items so far:" << m_items.size();
        Q_EMIT watcherAvailableChanged();
        scanExistingItems();
        QDBusMessage sig = QDBusMessage::createSignal(
            kPath, kInterface, QStringLiteral("StatusNotifierHostRegistered"));
        bus.send(sig);
        return;
    }
    attachToExistingWatcher();
}

void SystemTray::attachToExistingWatcher()
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!m_registerWarned) {
        m_registerWarned = true;
        QString ownerInfo = QStringLiteral("unknown");
        QDBusMessage ownerMsg = QDBusMessage::createMethodCall(
            QStringLiteral("org.freedesktop.DBus"),
            QStringLiteral("/org/freedesktop/DBus"),
            QStringLiteral("org.freedesktop.DBus"),
            QStringLiteral("GetNameOwner"));
        ownerMsg << kService;
        const QDBusMessage ownerReply = bus.call(ownerMsg, QDBus::Block, 500);
        if (ownerReply.type() == QDBusMessage::ReplyMessage && !ownerReply.arguments().isEmpty()) {
            const QString owner = ownerReply.arguments().at(0).toString();
            ownerInfo = owner;
            QDBusMessage pidMsg = QDBusMessage::createMethodCall(
                QStringLiteral("org.freedesktop.DBus"),
                QStringLiteral("/org/freedesktop/DBus"),
                QStringLiteral("org.freedesktop.DBus"),
                QStringLiteral("GetConnectionUnixProcessID"));
            pidMsg << owner;
            const QDBusMessage pidReply = bus.call(pidMsg, QDBus::Block, 500);
            if (pidReply.type() == QDBusMessage::ReplyMessage && !pidReply.arguments().isEmpty()) {
                const uint pid = pidReply.arguments().at(0).toUInt();
                QFile comm(QStringLiteral("/proc/%1/comm").arg(pid));
                QString commName;
                if (comm.open(QIODevice::ReadOnly))
                    commName = QString::fromUtf8(comm.readAll()).trimmed();
                ownerInfo += QStringLiteral(" pid %1 comm %2").arg(pid).arg(commName);
            }
        }
        qInfo().noquote() << "[tray] attaching to existing StatusNotifierWatcher ("
                          << ownerInfo << ")";
    }
    m_clientMode = true;
    m_registered = false;
    m_watcherAvailable = true;
    Q_EMIT watcherAvailableChanged();
    if (!m_remoteSignalsConnected) {
        bus.connect(kService, kPath, kInterface,
                    QStringLiteral("StatusNotifierItemRegistered"),
                    this, SLOT(onRemoteItemRegistered(QString)));
        bus.connect(kService, kPath, kInterface,
                    QStringLiteral("StatusNotifierItemUnregistered"),
                    this, SLOT(onRemoteItemUnregistered(QString)));
        m_remoteSignalsConnected = true;
    }
    QDBusMessage hostMsg = QDBusMessage::createMethodCall(
        kService, kPath, kInterface, QStringLiteral("RegisterStatusNotifierHost"));
    hostMsg << bus.baseService();
    bus.call(hostMsg, QDBus::Block, 600);
    scanWatcherItems();
}

void SystemTray::scanWatcherItems()
{
    QDBusMessage msg = QDBusMessage::createMethodCall(
        kService, kPath, QStringLiteral("org.freedesktop.DBus.Properties"),
        QStringLiteral("Get"));
    msg << kInterface << QStringLiteral("RegisteredStatusNotifierItems");
    const QDBusMessage reply = QDBusConnection::sessionBus().call(msg, QDBus::Block, 800);
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty())
        return;
    QVariant value = reply.arguments().at(0);
    if (value.userType() == qMetaTypeId<QDBusVariant>())
        value = value.value<QDBusVariant>().variant();
    QStringList items;
    if (value.userType() == qMetaTypeId<QDBusArgument>())
        items = qdbus_cast<QStringList>(value);
    else
        items = value.toStringList();
    for (const QString &key : items) {
        if (key.isEmpty())
            continue;
        QString service;
        QString path;
        splitItemKey(key, &service, &path);
        addItem(service, path);
    }
}

void SystemTray::onRemoteItemRegistered(const QString &key)
{
    if (!m_clientMode || key.isEmpty())
        return;
    QString service;
    QString path;
    splitItemKey(key, &service, &path);
    addItem(service, path);
}

void SystemTray::onRemoteItemUnregistered(const QString &key)
{
    if (!m_clientMode || key.isEmpty())
        return;
    QString service;
    QString path;
    splitItemKey(key, &service, &path);
    removeItem(service);
}

void SystemTray::onNameOwnerChanged(const QString &name, const QString &oldOwner,
                                    const QString &newOwner)
{
    Q_UNUSED(oldOwner);
    if (name == kService) {
        if (newOwner.isEmpty()) {
            if (m_registered || m_clientMode) {
                m_registered = false;
                m_clientMode = false;
                m_watcherAvailable = false;
                Q_EMIT watcherAvailableChanged();
            }
        } else if (!m_registered) {
            attachToExistingWatcher();
        }
    } else if (name.startsWith(QLatin1String("org.kde.StatusNotifierItem"))) {
        if (newOwner.isEmpty()) {
            removeItem(name);
        } else {
            addItem(name, QStringLiteral("/StatusNotifierItem"));
        }
    }
}

void SystemTray::scanExistingItems()
{
    QDBusMessage msg = QDBusMessage::createMethodCall(
        QStringLiteral("org.freedesktop.DBus"),
        QStringLiteral("/org/freedesktop/DBus"),
        QStringLiteral("org.freedesktop.DBus"),
        QStringLiteral("ListNames"));
    const QDBusMessage reply = QDBusConnection::sessionBus().call(msg, QDBus::Block, 800);
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty())
        return;
    const QStringList names = reply.arguments().at(0).toStringList();
    for (const QString &name : names) {
        if (name.startsWith(QLatin1String("org.kde.StatusNotifierItem")))
            addItem(name, QStringLiteral("/StatusNotifierItem"));
    }
}

void SystemTray::sendStatusNotifierSignal(const QString &signal, const QString &arg)
{
    if (m_clientMode)
        return;
    QDBusMessage sig = QDBusMessage::createSignal(kPath, kInterface, signal);
    if (!arg.isEmpty())
        sig << arg;
    QDBusConnection::sessionBus().send(sig);
}

QVariantList SystemTray::items() const
{
    QVariantList list;
    for (const TrayItem &item : m_items) {
        QVariantMap map;
        map.insert(QStringLiteral("service"), item.service);
        map.insert(QStringLiteral("path"), item.path);
        map.insert(QStringLiteral("iconKey"), item.iconKey);
        map.insert(QStringLiteral("iconName"), item.iconName);
        map.insert(QStringLiteral("title"), item.title);
        map.insert(QStringLiteral("attention"), item.attention);
        list.append(map);
    }
    return list;
}

void SystemTray::addItem(const QString &service, const QString &path)
{
    if (service.isEmpty())
        return;
    const QString normalizedPath = path.isEmpty()
        ? QStringLiteral("/StatusNotifierItem") : path;
    for (int i = 0; i < m_items.size(); ++i) {
        if (m_items.at(i).service == service) {
            if (m_items.at(i).path == normalizedPath)
                return;
            removeItem(service);
            break;
        }
    }
    m_items.append(TrayItem{service, normalizedPath,
                            QString(), QString(), QString(), QString(), false});
    qInfo().noquote() << "[tray] item added" << service << "path" << m_items.last().path
                      << "total:" << m_items.size();
    auto *bridge = new TrayBridge(this, service, m_items.last().path, this);
    m_bridges.insert(service, bridge);
    refreshItem(service);
    Q_EMIT countChanged();
    Q_EMIT itemsChanged();
    sendStatusNotifierSignal(QStringLiteral("StatusNotifierItemRegistered"), service);
}

void SystemTray::removeItem(const QString &service)
{
    int index = -1;
    for (int i = 0; i < m_items.size(); ++i) {
        if (m_items.at(i).service == service) {
            index = i;
            break;
        }
    }
    if (index < 0)
        return;
    const QString removedService = m_items.at(index).service;
    if (auto *bridge = m_bridges.take(service)) {
        QDBusConnection::sessionBus().disconnect(
            service, m_items.at(index).path, QStringLiteral("org.freedesktop.DBus.Properties"),
            QStringLiteral("PropertiesChanged"), bridge,
            SLOT(onPropertiesChanged(QString,QVariantMap,QStringList)));
        bridge->deleteLater();
    }
    if (m_menuService == service)
        closeMenu();
    m_items.removeAt(index);
    qInfo().noquote() << "[tray] item removed" << removedService
                      << "total:" << m_items.size();
    Q_EMIT countChanged();
    Q_EMIT itemsChanged();
    sendStatusNotifierSignal(QStringLiteral("StatusNotifierItemUnregistered"), service);
}

void SystemTray::removeService(const QString &service)
{
    removeItem(service);
}

void SystemTray::refreshItem(const QString &service)
{
    int index = -1;
    for (int i = 0; i < m_items.size(); ++i) {
        if (m_items.at(i).service == service) {
            index = i;
            break;
        }
    }
    if (index < 0)
        return;
    const QString path = m_items.at(index).path;
    QDBusMessage msg = QDBusMessage::createMethodCall(
        service, path, QStringLiteral("org.freedesktop.DBus.Properties"),
        QStringLiteral("GetAll"));
    msg << kItemInterface;
    const QDBusMessage reply = QDBusConnection::sessionBus().call(msg, QDBus::Block, 800);
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty())
        return;
    const QVariantMap props = variantToMap(reply.arguments().at(0));
    if (props.isEmpty())
        return;

    const QString status = props.value(QStringLiteral("Status")).toString();
    const QString iconName = props.value(QStringLiteral("IconName")).toString();
    const QString title = props.value(QStringLiteral("Title")).toString();
    QVariant menuVar = props.value(QStringLiteral("Menu"));
    QString menu = menuVar.toString();
    if (menu.isEmpty() && menuVar.userType() == qMetaTypeId<QDBusObjectPath>())
        menu = menuVar.value<QDBusObjectPath>().path();

    QImage image = decodePixmaps(props.value(QStringLiteral("IconPixmap")));
    if (image.isNull() && status == QLatin1String("NeedsAttention"))
        image = decodePixmaps(props.value(QStringLiteral("AttentionIconPixmap")));
    QString iconKey;
    if (!image.isNull()) {
        iconKey = service + QLatin1Char('#') + QString::number(m_iconSerial++);
        m_icons.insert(iconKey, image);
    }
    const QString fallbackName = iconName.isEmpty()
        ? QStringLiteral("application-x-executable") : iconName;
    const bool attention = status == QLatin1String("NeedsAttention");

    TrayItem &item = m_items[index];
    const bool changed = item.iconKey != iconKey || item.iconName != fallbackName
        || item.title != title || item.menu != menu || item.attention != attention;
    if (!changed)
        return;
    item.iconKey = iconKey;
    item.iconName = fallbackName;
    item.title = title;
    item.menu = menu;
    item.attention = attention;
    qInfo().noquote() << "[tray] icon refresh" << service
                      << "iconName:" << item.iconName
                      << "hasPixmap:" << !item.iconKey.isEmpty()
                      << "title:" << item.title;
    Q_EMIT itemsChanged();
}

void SystemTray::activate(int row)
{
    if (row < 0 || row >= m_items.size())
        return;
    const TrayItem item = m_items.at(row);
    QDBusMessage msg = QDBusMessage::createMethodCall(
        item.service, item.path, kItemInterface, QStringLiteral("Activate"));
    msg << 0 << 0;
    QDBusConnection::sessionBus().asyncCall(msg, 800);
}

void SystemTray::openMenu(int row)
{
    if (row < 0 || row >= m_items.size())
        return;
    const TrayItem item = m_items.at(row);
    closeMenu();
    if (item.menu.isEmpty()) {
        QDBusMessage msg = QDBusMessage::createMethodCall(
            item.service, item.path, kItemInterface, QStringLiteral("ContextMenu"));
        msg << 0 << 0;
        QDBusConnection::sessionBus().asyncCall(msg, 800);
        return;
    }
    m_menuService = item.service;
    m_menuObjectPath = item.menu;

    QDBusMessage about = QDBusMessage::createMethodCall(
        m_menuService, m_menuObjectPath, kMenuInterface, QStringLiteral("AboutToShow"));
    about << 0;
    QDBusConnection::sessionBus().call(about, QDBus::Block, 300);

    loadMenuLayout();
    if (!m_menuItems.isEmpty())
        Q_EMIT menuRequested();
}

void SystemTray::loadMenuLayout()
{
    m_menuNodes.clear();
    m_menuPath.clear();
    m_menuRowNode.clear();
    m_menuItems.clear();

    QDBusMessage msg = QDBusMessage::createMethodCall(
        m_menuService, m_menuObjectPath, kMenuInterface, QStringLiteral("GetLayout"));
    msg << 0 << -1 << QStringList();
    const QDBusMessage reply = QDBusConnection::sessionBus().call(msg, QDBus::Block, 800);
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().size() < 2) {
        Q_EMIT menuItemsChanged();
        return;
    }
    const QVariant layoutVar = reply.arguments().at(1);
    if (layoutVar.userType() != qMetaTypeId<QDBusArgument>()) {
        Q_EMIT menuItemsChanged();
        return;
    }
    const QDBusArgument &layout = qvariant_cast<QDBusArgument>(layoutVar);
    const int root = parseMenuNode(layout);
    m_menuPath.append(root);
    rebuildMenuItems();
    Q_EMIT menuItemsChanged();
}

int SystemTray::parseMenuNode(const QDBusArgument &arg)
{
    const int index = m_menuNodes.size();
    m_menuNodes.append(MenuNode{});
    MenuNode node;
    arg.beginStructure();
    arg >> node.id;
    arg >> node.props;
    arg.beginArray();
    while (!arg.atEnd()) {
        QDBusVariant qv;
        arg >> qv;
        QVariant v = qv.variant();
        if (v.userType() == qMetaTypeId<QDBusVariant>())
            v = v.value<QDBusVariant>().variant();
        if (v.userType() != qMetaTypeId<QDBusArgument>())
            continue;
        const QDBusArgument &childArg = qvariant_cast<QDBusArgument>(v);
        node.children.append(parseMenuNode(childArg));
    }
    arg.endArray();
    arg.endStructure();
    m_menuNodes[index] = node;
    return index;
}

void SystemTray::rebuildMenuItems()
{
    m_menuItems.clear();
    m_menuRowNode.clear();
    if (m_menuPath.isEmpty() || m_menuNodes.isEmpty())
        return;
    const int currentNode = m_menuPath.last();
    if (currentNode < 0 || currentNode >= m_menuNodes.size())
        return;
    const QList<int> children = m_menuNodes.at(currentNode).children;
    for (int childIndex : children) {
        if (childIndex < 0 || childIndex >= m_menuNodes.size())
            continue;
        const MenuNode &child = m_menuNodes.at(childIndex);
        const QVariantMap &p = child.props;
        if (!p.value(QStringLiteral("visible"), true).toBool())
            continue;
        if (p.value(QStringLiteral("type")).toString() == QLatin1String("separator")) {
            QVariantMap entry;
            entry.insert(QStringLiteral("separator"), true);
            m_menuItems.append(entry);
            m_menuRowNode.append(-1);
            continue;
        }
        QString label = p.value(QStringLiteral("label")).toString();
        label.replace(QStringLiteral("_"), QStringLiteral(""));
        const bool enabled = p.value(QStringLiteral("enabled"), true).toBool();
        const QString toggleType = p.value(QStringLiteral("toggle-type")).toString();
        const bool checkable = !toggleType.isEmpty()
            || p.contains(QStringLiteral("toggle-state"));
        const bool checked = p.value(QStringLiteral("toggle-state")).toInt() == 1;
        const bool hasSubmenu = p.value(QStringLiteral("children-display")).toString()
                == QLatin1String("submenu")
            || !child.children.isEmpty();
        QVariantMap entry;
        entry.insert(QStringLiteral("separator"), false);
        entry.insert(QStringLiteral("label"), label);
        entry.insert(QStringLiteral("enabled"), enabled);
        entry.insert(QStringLiteral("checkable"), checkable);
        entry.insert(QStringLiteral("checked"), checked);
        entry.insert(QStringLiteral("hasSubmenu"), hasSubmenu);
        m_menuItems.append(entry);
        m_menuRowNode.append(childIndex);
    }
}

void SystemTray::enterSubmenu(int row)
{
    if (row < 0 || row >= m_menuRowNode.size())
        return;
    const int nodeIndex = m_menuRowNode.at(row);
    if (nodeIndex < 0 || nodeIndex >= m_menuNodes.size())
        return;
    if (m_menuNodes.at(nodeIndex).children.isEmpty()
        && m_menuNodes.at(nodeIndex).props.value(QStringLiteral("children-display")).toString()
               != QLatin1String("submenu"))
        return;
    m_menuPath.append(nodeIndex);
    rebuildMenuItems();
    Q_EMIT menuItemsChanged();
}

void SystemTray::openOverflow(int startRow)
{
    closeMenu();
    if (startRow < 0)
        startRow = 0;
    if (startRow >= m_items.size())
        return;
    m_overflowMode = true;
    m_overflowStart = startRow;
    for (int i = startRow; i < m_items.size(); ++i) {
        const TrayItem &item = m_items.at(i);
        QString label = item.title;
        if (label.isEmpty())
            label = item.service;
        QVariantMap entry;
        entry.insert(QStringLiteral("separator"), false);
        entry.insert(QStringLiteral("label"), label);
        entry.insert(QStringLiteral("enabled"), true);
        entry.insert(QStringLiteral("checkable"), false);
        entry.insert(QStringLiteral("checked"), false);
        entry.insert(QStringLiteral("hasSubmenu"), false);
        m_menuItems.append(entry);
        m_menuRowNode.append(i);
    }
    if (m_menuItems.isEmpty())
        return;
    Q_EMIT menuItemsChanged();
    Q_EMIT menuRequested();
}

void SystemTray::activateMenuItem(int row)
{
    if (row < 0 || row >= m_menuRowNode.size())
        return;
    if (m_overflowMode) {
        activate(m_menuRowNode.at(row));
        return;
    }
    const int nodeIndex = m_menuRowNode.at(row);
    if (nodeIndex < 0 || nodeIndex >= m_menuNodes.size())
        return;
    const int id = m_menuNodes.at(nodeIndex).id;
    QDBusMessage msg = QDBusMessage::createMethodCall(
        m_menuService, m_menuObjectPath, kMenuInterface, QStringLiteral("Event"));
    msg << id << QStringLiteral("clicked")
        << QVariant::fromValue(QDBusVariant(QVariant(QStringLiteral(""))))
        << uint(0);
    QDBusConnection::sessionBus().asyncCall(msg, 800);
}

void SystemTray::menuBack()
{
    if (m_menuPath.size() <= 1)
        return;
    m_menuPath.removeLast();
    rebuildMenuItems();
    Q_EMIT menuItemsChanged();
}

void SystemTray::closeMenu()
{
    const bool had = !m_menuItems.isEmpty() || !m_menuService.isEmpty();
    m_overflowMode = false;
    m_overflowStart = 0;
    m_menuService.clear();
    m_menuObjectPath.clear();
    m_menuNodes.clear();
    m_menuPath.clear();
    m_menuRowNode.clear();
    m_menuItems.clear();
    if (had)
        Q_EMIT menuItemsChanged();
}

QString SystemTray::introspect(const QString &path) const
{
    if (path != kPath)
        return QStringLiteral("<node/>");
    return QStringLiteral("<node>\n") + QString::fromLatin1(kIntrospectXml)
        + QStringLiteral("</node>\n");
}

bool SystemTray::handleMessage(const QDBusMessage &message,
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
        connection.send(message.createReply(QVariant(introspect(kPath))));
        return true;
    }

    if (iface == QLatin1String("org.freedesktop.DBus.Properties")) {
        const QVariantList args = message.arguments();
        if (args.size() < 2) {
            sendError(QStringLiteral("Bad property request"));
            return true;
        }
        const QString prop = args.at(1).toString();
        QStringList registered;
        for (const TrayItem &item : m_items) {
            registered.append(item.path == QLatin1String("/StatusNotifierItem")
                ? item.service : item.service + item.path);
        }
        QVariant value;
        if (prop == QLatin1String("RegisteredStatusNotifierItems"))
            value = registered;
        else if (prop == QLatin1String("IsStatusNotifierHostRegistered"))
            value = true;
        else if (prop == QLatin1String("ProtocolVersion"))
            value = 0;
        else {
            sendError(QStringLiteral("Unknown property"));
            return true;
        }
        QDBusMessage reply = message.createReply();
        if (member == QLatin1String("Get")) {
            reply << QVariant::fromValue(QDBusVariant(value));
        } else if (member == QLatin1String("GetAll")) {
            QVariantMap all;
            all.insert(QStringLiteral("RegisteredStatusNotifierItems"), registered);
            all.insert(QStringLiteral("IsStatusNotifierHostRegistered"), true);
            all.insert(QStringLiteral("ProtocolVersion"), 0);
            reply << all;
        } else {
            sendError(QStringLiteral("Unknown properties method"));
            return true;
        }
        connection.send(reply);
        return true;
    }

    if (iface != kInterface && !iface.isEmpty()) {
        sendError(QStringLiteral("Unknown interface"));
        return true;
    }

    if (member == QLatin1String("RegisterStatusNotifierItem")) {
        const QVariantList args = message.arguments();
        const QString arg = args.isEmpty() ? QString() : args.at(0).toString();
        if (!arg.isEmpty()) {
            QString service = arg;
            QString path = QStringLiteral("/StatusNotifierItem");
            if (arg.startsWith(QLatin1Char('/'))) {
                service = message.service();
                path = arg;
            }
            addItem(service, path);
        }
        connection.send(message.createReply());
        return true;
    }

    if (member == QLatin1String("RegisterStatusNotifierHost")) {
        connection.send(message.createReply());
        return true;
    }

    sendError(QStringLiteral("Unknown method"));
    return true;
}
