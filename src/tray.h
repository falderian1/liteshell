#pragma once

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusVirtualObject>
#include <QHash>
#include <QImage>
#include <QList>
#include <QObject>
#include <QQuickImageProvider>
#include <QString>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>

class SystemTray;

class TrayBridge : public QObject
{
    Q_OBJECT
public:
    TrayBridge(SystemTray *tray, const QString &service, const QString &path,
               QObject *parent = nullptr);

public Q_SLOTS:
    void onPropertiesChanged(const QString &interface,
                             const QVariantMap &changed,
                             const QStringList &invalidated);
    void onNewIcon();
    void onNewAttentionIcon();
    void onNewOverlayIcon();
    void onNewStatus(const QString &status);
    void onNewTitle();
    void onNewToolTip();

private:
    SystemTray *m_tray = nullptr;
    QString m_service;
    QString m_path;
};

class TrayIconProvider : public QQuickImageProvider
{
public:
    explicit TrayIconProvider(SystemTray *tray);
    QImage requestImage(const QString &id, QSize *size,
                        const QSize &requestedSize) override;

private:
    SystemTray *m_tray = nullptr;
};

class SystemTray : public QDBusVirtualObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList items READ items NOTIFY itemsChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(bool watcherAvailable READ watcherAvailable NOTIFY watcherAvailableChanged)
    Q_PROPERTY(QVariantList menuItems READ menuItems NOTIFY menuItemsChanged)
    Q_PROPERTY(bool menuCanGoBack READ menuCanGoBack NOTIFY menuItemsChanged)

public:
    explicit SystemTray(QObject *parent = nullptr);
    ~SystemTray() override;

    QVariantList items() const;
    int count() const { return m_items.size(); }
    bool watcherAvailable() const { return m_watcherAvailable; }
    QVariantList menuItems() const { return m_menuItems; }
    bool menuCanGoBack() const { return m_menuPath.size() > 1; }

    QImage iconFor(const QString &key) const { return m_icons.value(key); }

    Q_INVOKABLE void activate(int row);
    Q_INVOKABLE void openMenu(int row);
    Q_INVOKABLE void openOverflow(int startRow);
    Q_INVOKABLE void activateMenuItem(int row);
    Q_INVOKABLE void enterSubmenu(int row);
    Q_INVOKABLE void menuBack();
    Q_INVOKABLE void closeMenu();

    void refreshItem(const QString &service);
    void removeService(const QString &service);

    QString introspect(const QString &path) const override;
    bool handleMessage(const QDBusMessage &message,
                       const QDBusConnection &connection) override;

Q_SIGNALS:
    void itemsChanged();
    void countChanged();
    void watcherAvailableChanged();
    void menuItemsChanged();
    void menuRequested();

private Q_SLOTS:
    void tryRegister();
    void onNameOwnerChanged(const QString &name, const QString &oldOwner,
                            const QString &newOwner);
    void onRemoteItemRegistered(const QString &key);
    void onRemoteItemUnregistered(const QString &key);

private:
    struct TrayItem {
        QString service;
        QString path;
        QString iconKey;
        QString iconName;
        QString title;
        QString menu;
        bool attention = false;
    };

    struct MenuNode {
        int id = 0;
        QVariantMap props;
        QList<int> children;
    };

    void scanExistingItems();
    void attachToExistingWatcher();
    void scanWatcherItems();
    void addItem(const QString &service, const QString &path);
    void removeItem(const QString &service);
    void loadMenuLayout();
    void rebuildMenuItems();
    int parseMenuNode(const QDBusArgument &arg);
    void sendStatusNotifierSignal(const QString &signal, const QString &arg = QString());

    QList<TrayItem> m_items;
    QHash<QString, TrayBridge *> m_bridges;
    QHash<QString, QImage> m_icons;
    int m_iconSerial = 1;

    bool m_registered = false;
    bool m_clientMode = false;
    bool m_remoteSignalsConnected = false;
    bool m_registerWarned = false;
    bool m_watcherAvailable = false;
    QTimer m_retryTimer;

    QList<MenuNode> m_menuNodes;
    QList<int> m_menuPath;
    QList<int> m_menuRowNode;
    QVariantList m_menuItems;
    QString m_menuService;
    QString m_menuObjectPath;
    bool m_overflowMode = false;
    int m_overflowStart = 0;
};
