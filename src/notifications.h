#pragma once

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusVirtualObject>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>

class NotificationServer : public QDBusVirtualObject
{
    Q_OBJECT
    Q_PROPERTY(bool available READ available NOTIFY changed)
    Q_PROPERTY(bool doNotDisturb READ doNotDisturb WRITE setDoNotDisturb NOTIFY changed)
    Q_PROPERTY(int count READ count NOTIFY changed)
    Q_PROPERTY(QVariantList history READ history NOTIFY changed)
    Q_PROPERTY(bool hasToast READ hasToast NOTIFY toastChanged)
    Q_PROPERTY(QVariantMap toast READ toast NOTIFY toastChanged)

public:
    explicit NotificationServer(QObject *parent = nullptr);
    ~NotificationServer() override;

    bool available() const { return m_available; }
    bool doNotDisturb() const { return m_dnd; }
    void setDoNotDisturb(bool enabled);
    int count() const { return m_history.size(); }
    QVariantList history() const { return m_history; }
    bool hasToast() const { return m_hasToast; }
    QVariantMap toast() const { return m_toast; }

    Q_INVOKABLE void dismissToast();
    Q_INVOKABLE void invokeAction(int id, const QString &key);
    Q_INVOKABLE void invokeDefault(int id);
    Q_INVOKABLE void removeNotification(int id);
    Q_INVOKABLE void clearHistory();

    QString introspect(const QString &path) const override;
    bool handleMessage(const QDBusMessage &message,
                       const QDBusConnection &connection) override;

Q_SIGNALS:
    void changed();
    void toastChanged();

private Q_SLOTS:
    void tryRegister();
    void onNameOwnerChanged(const QString &name, const QString &oldOwner,
                            const QString &newOwner);
    void onToastTimeout();

private:
    void notifyClosed(int id, int reason);
    void actionInvoked(int id, const QString &key);

    QTimer m_retryTimer;
    QTimer m_toastTimer;
    bool m_registered = false;
    bool m_available = false;
    bool m_dnd = false;
    bool m_hasToast = false;
    int m_nextId = 1;
    QVariantList m_history;
    QVariantMap m_toast;
};
