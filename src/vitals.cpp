#include "vitals.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QProcessEnvironment>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QTimer>

#include <cmath>

namespace {

QString readText(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    return QString::fromLatin1(f.readAll()).trimmed();
}

int readMilli(const QString &path)
{
    const QString s = readText(path);
    bool ok = false;
    const int v = s.toInt(&ok);
    return ok ? v : -1;
}

bool roughlyEqual(double a, double b)
{
    return std::fabs(a - b) < 0.05;
}

} // namespace

VitalsController::VitalsController(QObject *parent)
    : QObject(parent)
{
    m_hasNvidiaTool = !QStandardPaths::findExecutable(QStringLiteral("nvidia-smi")).isEmpty();
    refresh();

    auto *timer = new QTimer(this);
    timer->setInterval(1500);
    connect(timer, &QTimer::timeout, this, &VitalsController::refresh);
    timer->start();
    QTimer::singleShot(500, this, &VitalsController::refresh);
}

void VitalsController::refresh()
{
    const double oldCpu = m_cpuUsage;
    const double oldCpuTemp = m_cpuTemp;
    const double oldMem = m_memUsage;
    const double oldDisk = m_diskUsage;
    const double oldMemUsed = m_memUsedGb;
    const double oldMemTotal = m_memTotalGb;
    const double oldGpu = m_gpuUsage;
    const double oldGpuTemp = m_gpuTemp;
    const bool oldHasGpu = m_hasGpu;
    const QString oldGpuName = m_gpuName;

    refreshCpu();
    refreshMemory();
    refreshDisk();
    refreshCpuTemp();
    refreshGpu();

    if (!roughlyEqual(oldCpu, m_cpuUsage)
        || !roughlyEqual(oldCpuTemp, m_cpuTemp)
        || !roughlyEqual(oldMem, m_memUsage)
        || !roughlyEqual(oldDisk, m_diskUsage)
        || !roughlyEqual(oldMemUsed, m_memUsedGb)
        || !roughlyEqual(oldMemTotal, m_memTotalGb)
        || !roughlyEqual(oldGpu, m_gpuUsage)
        || !roughlyEqual(oldGpuTemp, m_gpuTemp)
        || oldHasGpu != m_hasGpu
        || oldGpuName != m_gpuName) {
        Q_EMIT changed();
    }
}

void VitalsController::refreshCpu()
{
    QFile f(QStringLiteral("/proc/stat"));
    if (!f.open(QIODevice::ReadOnly))
        return;
    const QByteArray first = f.readLine();
    const QList<QByteArray> parts = first.simplified().split(' ');
    if (parts.size() < 5 || parts[0] != "cpu")
        return;
    quint64 total = 0;
    quint64 idle = 0;
    bool ok = false;
    for (int i = 1; i < parts.size(); ++i) {
        const quint64 v = parts[i].toULongLong(&ok);
        if (!ok)
            continue;
        total += v;
        if (i == 4 || i == 5)
            idle += v;
    }
    if (m_prevTotal > 0 && total > m_prevTotal) {
        const double dTotal = double(total - m_prevTotal);
        const double dIdle = double(idle > m_prevIdle ? idle - m_prevIdle : 0);
        if (dTotal > 0.0)
            m_cpuUsage = qBound(0.0, (dTotal - dIdle) * 100.0 / dTotal, 100.0);
    }
    m_prevTotal = total;
    m_prevIdle = idle;
}

void VitalsController::refreshMemory()
{
    QFile f(QStringLiteral("/proc/meminfo"));
    if (!f.open(QIODevice::ReadOnly))
        return;
    double totalKb = 0.0;
    double availableKb = 0.0;
    double freeKb = 0.0;
    double buffersKb = 0.0;
    double cachedKb = 0.0;
    while (!f.atEnd()) {
        const QString line = QString::fromLatin1(f.readLine());
        const QStringList parts = line.simplified().split(QLatin1Char(' '));
        if (parts.size() < 2)
            continue;
        const double kb = parts[1].toDouble();
        if (parts[0] == QLatin1String("MemTotal:"))
            totalKb = kb;
        else if (parts[0] == QLatin1String("MemAvailable:"))
            availableKb = kb;
        else if (parts[0] == QLatin1String("MemFree:"))
            freeKb = kb;
        else if (parts[0] == QLatin1String("Buffers:"))
            buffersKb = kb;
        else if (parts[0] == QLatin1String("Cached:"))
            cachedKb = kb;
    }
    if (totalKb <= 0.0)
        return;
    if (availableKb <= 0.0)
        availableKb = freeKb + buffersKb + cachedKb;
    const double usedKb = qMax(0.0, totalKb - availableKb);
    m_memTotalGb = totalKb / 1024.0 / 1024.0;
    m_memUsedGb = usedKb / 1024.0 / 1024.0;
    m_memUsage = qBound(0.0, usedKb * 100.0 / totalKb, 100.0);
}

void VitalsController::refreshDisk()
{
    const QStorageInfo storage(QStringLiteral("/"));
    if (!storage.isValid() || storage.bytesTotal() <= 0)
        return;
    const double used = double(storage.bytesTotal() - storage.bytesAvailable());
    m_diskUsage = qBound(0.0, used * 100.0 / double(storage.bytesTotal()), 100.0);
}

void VitalsController::refreshCpuTemp()
{
    double best = -1.0;
    auto consider = [&best](int milli) {
        if (milli <= 0)
            return;
        double c = milli / 1000.0;
        if (c > 150.0)
            c = milli / 10.0;
        if (c < -20.0 || c > 130.0)
            return;
        if (c > best)
            best = c;
    };

    const QDir hwmon(QStringLiteral("/sys/class/hwmon"));
    for (const QString &entry : hwmon.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        const QString dir = hwmon.filePath(entry);
        const QString name = readText(dir + QStringLiteral("/name")).toLower();
        const bool likelyCpu = name.contains(QLatin1String("coretemp"))
            || name.contains(QLatin1String("k10temp"))
            || name.contains(QLatin1String("zenpower"))
            || name.contains(QLatin1String("cpu"))
            || name.contains(QLatin1String("soc_thermal"));
        if (!likelyCpu)
            continue;
        const QDir d(dir);
        for (const QString &f : d.entryList({QStringLiteral("temp*_input")}, QDir::Files)) {
            consider(readMilli(dir + QLatin1Char('/') + f));
        }
    }

    if (best < 0.0) {
        const QDir thermal(QStringLiteral("/sys/class/thermal"));
        for (const QString &entry : thermal.entryList({QStringLiteral("thermal_zone*")}, QDir::Dirs)) {
            const QString dir = thermal.filePath(entry);
            const QString type = readText(dir + QStringLiteral("/type")).toLower();
            if (type.contains(QLatin1String("cpu"))
                || type.contains(QLatin1String("x86_pkg"))
                || type.contains(QLatin1String("soc"))) {
                const QString temp = readText(dir + QStringLiteral("/temp"));
                bool ok = false;
                const int milli = temp.toInt(&ok);
                if (ok)
                    consider(milli);
            }
        }
    }
    m_cpuTemp = best;
}

void VitalsController::refreshGpu()
{
    if (m_sysGpuBusyPath.isEmpty() && m_hasNvidiaTool) {
        queryNvidia();
        return;
    }

    if (m_hasSysGpu) {
        bool ok = false;
        const double u = readText(m_sysGpuBusyPath).toDouble(&ok);
        if (ok)
            m_gpuUsage = qBound(0.0, u, 100.0);
        if (!m_sysGpuTempPath.isEmpty()) {
            const int milli = readMilli(m_sysGpuTempPath);
            if (milli > 0) {
                double c = milli / 1000.0;
                if (c > 150.0)
                    c = milli / 10.0;
                if (c > -20.0 && c < 130.0)
                    m_gpuTemp = c;
            }
        }
        m_hasGpu = true;
        return;
    }

    const QDir drm(QStringLiteral("/sys/class/drm"));
    const QStringList cards = drm.entryList({QStringLiteral("card[0-9]*")}, QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &card : cards) {
        if (card.contains(QLatin1Char('-')))
            continue;
        const QString dev = drm.filePath(card) + QStringLiteral("/device");
        if (!QFileInfo::exists(dev))
            continue;
        const QString vendor = readText(dev + QStringLiteral("/vendor")).toLower();
        if (vendor != QLatin1String("0x1002") && vendor != QLatin1String("0x8086"))
            continue;
        const QString busy = dev + QStringLiteral("/gpu_busy_percent");
        if (!QFileInfo::exists(busy))
            continue;
        m_sysGpuBusyPath = busy;
        m_hasSysGpu = true;
        const QString drv = readText(dev + QStringLiteral("/uevent"));
        if (vendor == QLatin1String("0x1002")) {
            m_gpuName = QStringLiteral("AMD GPU");
        } else if (vendor == QLatin1String("0x8086")) {
            m_gpuName = QStringLiteral("Intel GPU");
        } else {
            m_gpuName = card;
        }
        if (drv.contains(QLatin1String("amdgpu")))
            m_gpuName = QStringLiteral("AMD Radeon");
        else if (drv.contains(QLatin1String("i915")) || drv.contains(QLatin1String("xe")))
            m_gpuName = QStringLiteral("Intel GPU");

        const QDir hw(dev + QStringLiteral("/hwmon"));
        for (const QString &h : hw.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
            const QString hdir = hw.filePath(h);
            for (const QString &f : QDir(hdir).entryList({QStringLiteral("temp*_input")}, QDir::Files)) {
                const int milli = readMilli(hdir + QLatin1Char('/') + f);
                if (milli > 0) {
                    double c = milli / 1000.0;
                    if (c > 150.0)
                        c = milli / 10.0;
                    if (c > -20.0 && c < 130.0) {
                        m_sysGpuTempPath = hdir + QLatin1Char('/') + f;
                        break;
                    }
                }
            }
            if (!m_sysGpuTempPath.isEmpty())
                break;
        }
        break;
    }

    if (!m_hasSysGpu && m_hasNvidiaTool)
        queryNvidia();
}

void VitalsController::queryNvidia()
{
    if (m_nvidiaQueryActive || !m_hasNvidiaTool)
        return;
    const QString exe = QStandardPaths::findExecutable(QStringLiteral("nvidia-smi"));
    if (exe.isEmpty()) {
        m_hasNvidiaTool = false;
        return;
    }
    m_nvidiaQueryActive = true;
    auto *p = new QProcess(this);
    p->setProcessEnvironment(QProcessEnvironment::systemEnvironment());
    p->setStandardErrorFile(QProcess::nullDevice());
    auto done = [this, p]() {
        m_nvidiaQueryActive = false;
        p->deleteLater();
    };
    connect(p, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            [this, p, done](int code, QProcess::ExitStatus status) {
        if (status == QProcess::NormalExit && code == 0) {
            const QString out = QString::fromUtf8(p->readAllStandardOutput()).trimmed();
            const QString line = out.split(QLatin1Char('\n')).value(0);
            const QStringList parts = line.split(QLatin1Char(','));
            if (parts.size() >= 3) {
                m_gpuUsage = qBound(0.0, parts[0].trimmed().toDouble(), 100.0);
                m_gpuTemp = parts[1].trimmed().toDouble();
                m_gpuName = parts[2].trimmed();
                m_hasGpu = true;
                notifyChanged();
            }
        }
        done();
    });
    connect(p, &QProcess::errorOccurred, this, [this, done](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart) {
            m_hasNvidiaTool = false;
            done();
        }
    });
    p->start(exe, {QStringLiteral("--query-gpu=utilization.gpu,temperature.gpu,name"),
                   QStringLiteral("--format=csv,noheader,nounits")});
}

void VitalsController::notifyChanged()
{
    Q_EMIT changed();
}
