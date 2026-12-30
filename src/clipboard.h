#pragma once

#include <QByteArray>
#include <QObject>
#include <QProcess>
#include <QStringList>
#include <QVariantList>

class ClipboardManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList history READ history NOTIFY changed)
    Q_PROPERTY(bool available READ available NOTIFY changed)
    Q_PROPERTY(int count READ count NOTIFY changed)

public:
    explicit ClipboardManager(QObject *parent = nullptr);
    ~ClipboardManager() override;

    QVariantList history() const { return m_history; }
    bool available() const { return m_available; }
    int count() const { return m_history.size(); }

    Q_INVOKABLE void copyAt(int index);
    Q_INVOKABLE void removeAt(int index);
    Q_INVOKABLE void clear();

Q_SIGNALS:
    void changed();

private:
    void loadCache();
    void saveCache() const;
    void addText(const QString &text);
    void startWatch();
    void readCurrent();

    QVariantList m_history;
    bool m_available = false;
    QProcess *m_watch = nullptr;
    QByteArray m_buffer;
};
