#include "clipboard.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcessEnvironment>
#include <QStandardPaths>
#include <QTimer>

namespace {
constexpr int kMaxEntries = 50;
constexpr int kMaxChars = 20000;
const char kSeparator = '\x1e';

QString cacheFile()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    QDir().mkpath(dir);
    return dir + QStringLiteral("/clipboard.json");
}
} // namespace

ClipboardManager::ClipboardManager(QObject *parent)
    : QObject(parent)
{
    const bool hasTools = !QStandardPaths::findExecutable(QStringLiteral("wl-paste")).isEmpty()
        && !QStandardPaths::findExecutable(QStringLiteral("wl-copy")).isEmpty();
    const bool hasWayland = qEnvironmentVariableIsSet("WAYLAND_DISPLAY");
    m_available = hasTools && hasWayland;

    loadCache();
    Q_EMIT changed();

    if (m_available) {
        readCurrent();
        startWatch();
    }
}

ClipboardManager::~ClipboardManager()
{
    if (m_watch) {
        m_watch->disconnect(this);
        m_watch->kill();
        m_watch->waitForFinished(300);
        delete m_watch;
    }
}

void ClipboardManager::loadCache()
{
    QFile f(cacheFile());
    if (!f.open(QIODevice::ReadOnly))
        return;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
    if (!doc.isArray())
        return;
    const QJsonArray arr = doc.array();
    for (const QJsonValue &v : arr) {
        const QString text = v.toString();
        if (text.isEmpty() || m_history.contains(text) || m_history.size() >= kMaxEntries)
            continue;
        m_history.append(text);
    }
}

void ClipboardManager::saveCache() const
{
    QJsonArray arr;
    for (const QVariant &v : m_history)
        arr.append(v.toString());
    QFile f(cacheFile());
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return;
    f.write(QJsonDocument(arr).toJson(QJsonDocument::Compact));
}

void ClipboardManager::addText(const QString &raw)
{
    if (raw.isEmpty() || !m_available)
        return;
    QString text = raw;
    if (text.size() > kMaxChars)
        text = text.left(kMaxChars);
    if (text.isEmpty())
        return;
    const int existing = m_history.indexOf(text);
    if (existing >= 0)
        m_history.removeAt(existing);
    m_history.prepend(text);
    while (m_history.size() > kMaxEntries)
        m_history.removeLast();
    saveCache();
    Q_EMIT changed();
}

void ClipboardManager::readCurrent()
{
    const QString exe = QStandardPaths::findExecutable(QStringLiteral("wl-paste"));
    if (exe.isEmpty())
        return;
    auto *p = new QProcess(this);
    p->setProcessEnvironment(QProcessEnvironment::systemEnvironment());
    p->setStandardErrorFile(QProcess::nullDevice());
    connect(p, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            [this, p](int code, QProcess::ExitStatus status) {
        if (status == QProcess::NormalExit && code == 0) {
            const QString text = QString::fromUtf8(p->readAllStandardOutput());
            if (!text.isEmpty())
                addText(text);
        }
        p->deleteLater();
    });
    connect(p, &QProcess::errorOccurred, this, [p](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart)
            p->deleteLater();
    });
    QTimer::singleShot(700, p, [p]() {
        if (p->state() != QProcess::NotRunning)
            p->kill();
    });
    p->start(exe, {QStringLiteral("--no-newline")});
}

void ClipboardManager::startWatch()
{
    const QString exe = QStandardPaths::findExecutable(QStringLiteral("wl-paste"));
    if (exe.isEmpty())
        return;
    m_watch = new QProcess(this);
    m_watch->setProcessEnvironment(QProcessEnvironment::systemEnvironment());
    m_watch->setStandardErrorFile(QProcess::nullDevice());
    connect(m_watch, &QProcess::readyReadStandardOutput, this, [this]() {
        m_buffer.append(m_watch->readAllStandardOutput());
        int sep;
        while ((sep = m_buffer.indexOf(kSeparator)) >= 0) {
            const QByteArray chunk = m_buffer.left(sep);
            m_buffer.remove(0, sep + 1);
            if (!chunk.isEmpty())
                addText(QString::fromUtf8(chunk));
        }
        if (m_buffer.size() > 1024 * 1024)
            m_buffer.clear();
    });
    connect(m_watch, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            [this](int, QProcess::ExitStatus) {
        if (!m_available)
            return;
        QTimer::singleShot(1500, this, [this]() {
            if (m_watch && m_watch->state() == QProcess::NotRunning)
                startWatch();
        });
    });
    connect(m_watch, &QProcess::errorOccurred, this, [this](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart) {
            m_available = false;
            Q_EMIT changed();
        }
    });
    m_watch->start(exe, {QStringLiteral("--watch"), QStringLiteral("sh"),
                         QStringLiteral("-c"), QStringLiteral("cat; printf '\\036'")});
}

void ClipboardManager::copyAt(int index)
{
    if (index < 0 || index >= m_history.size())
        return;
    const QString text = m_history.at(index).toString();
    if (index != 0) {
        m_history.removeAt(index);
        m_history.prepend(text);
        saveCache();
        Q_EMIT changed();
    }
    const QString exe = QStandardPaths::findExecutable(QStringLiteral("wl-copy"));
    if (exe.isEmpty())
        return;
    auto *p = new QProcess(this);
    p->setStandardErrorFile(QProcess::nullDevice());
    connect(p, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), p,
            &QObject::deleteLater);
    connect(p, &QProcess::errorOccurred, p, [p](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart)
            p->deleteLater();
    });
    p->start(exe, {});
    p->write(text.toUtf8());
    p->closeWriteChannel();
}

void ClipboardManager::removeAt(int index)
{
    if (index < 0 || index >= m_history.size())
        return;
    m_history.removeAt(index);
    saveCache();
    Q_EMIT changed();
}

void ClipboardManager::clear()
{
    if (m_history.isEmpty())
        return;
    m_history.clear();
    saveCache();
    Q_EMIT changed();
}
