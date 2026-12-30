#pragma once

#include <QObject>
#include <QString>
#include <QVariantMap>

class MprisSignalWatcher : public QObject
{
    Q_OBJECT
public:
    explicit MprisSignalWatcher(const QString &service, QObject *parent = nullptr);

public Q_SLOTS:
    void onPropertiesChanged(const QString &interface,
                             const QVariantMap &changed,
                             const QStringList &invalidated);

Q_SIGNALS:
    void playerPropertiesChanged(const QString &service,
                                 const QVariantMap &changed);

private:
    QString m_service;
};

class MediaController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool hasPlayer READ hasPlayer NOTIFY changed)
    Q_PROPERTY(QString title READ title NOTIFY changed)
    Q_PROPERTY(QString artist READ artist NOTIFY changed)
    Q_PROPERTY(QString playbackStatus READ playbackStatus NOTIFY changed)
    Q_PROPERTY(bool playing READ playing NOTIFY changed)
    Q_PROPERTY(bool canGoPrevious READ canGoPrevious NOTIFY changed)
    Q_PROPERTY(bool canGoNext READ canGoNext NOTIFY changed)

public:
    explicit MediaController(QObject *parent = nullptr);

    bool hasPlayer() const { return m_hasPlayer; }
    QString title() const { return m_title; }
    QString artist() const { return m_artist; }
    QString playbackStatus() const { return m_playbackStatus; }
    bool playing() const { return m_playing; }
    bool canGoPrevious() const { return m_canGoPrevious; }
    bool canGoNext() const { return m_canGoNext; }

    Q_INVOKABLE void playPause();
    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();

Q_SIGNALS:
    void changed();

public Q_SLOTS:
    void onServiceRegistered(const QString &service);
    void onServiceUnregistered(const QString &service);
    void onPlayerPropertiesChanged(const QString &service, const QVariantMap &changed);

private Q_SLOTS:
    void onNameOwnerChanged(const QString &name, const QString &oldOwner,
                            const QString &newOwner);

private:
    void scanExisting();
    void fetchProps(const QString &service);
    void refreshSelection();
    void callPlayer(const QString &method);
    static QVariantMap variantToMap(const QVariant &value);
    static QStringList variantToStringList(const QVariant &value);

    QHash<QString, MprisSignalWatcher *> m_watchers;
    QHash<QString, QVariantMap> m_props;
    QString m_activeService;
    bool m_hasPlayer = false;
    QString m_title;
    QString m_artist;
    QString m_playbackStatus;
    bool m_playing = false;
    bool m_canGoPrevious = false;
    bool m_canGoNext = false;
};
