#pragma once

#include <QObject>
#include <QString>

class VitalsController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(double cpuUsage READ cpuUsage NOTIFY changed)
    Q_PROPERTY(double cpuTemp READ cpuTemp NOTIFY changed)
    Q_PROPERTY(double memUsage READ memUsage NOTIFY changed)
    Q_PROPERTY(double diskUsage READ diskUsage NOTIFY changed)
    Q_PROPERTY(double memUsedGb READ memUsedGb NOTIFY changed)
    Q_PROPERTY(double memTotalGb READ memTotalGb NOTIFY changed)
    Q_PROPERTY(double gpuUsage READ gpuUsage NOTIFY changed)
    Q_PROPERTY(double gpuTemp READ gpuTemp NOTIFY changed)
    Q_PROPERTY(bool hasGpu READ hasGpu NOTIFY changed)
    Q_PROPERTY(QString gpuName READ gpuName NOTIFY changed)

public:
    explicit VitalsController(QObject *parent = nullptr);

    double cpuUsage() const { return m_cpuUsage; }
    double cpuTemp() const { return m_cpuTemp; }
    double memUsage() const { return m_memUsage; }
    double diskUsage() const { return m_diskUsage; }
    double memUsedGb() const { return m_memUsedGb; }
    double memTotalGb() const { return m_memTotalGb; }
    double gpuUsage() const { return m_gpuUsage; }
    double gpuTemp() const { return m_gpuTemp; }
    bool hasGpu() const { return m_hasGpu; }
    QString gpuName() const { return m_gpuName; }

    Q_INVOKABLE void refresh();

Q_SIGNALS:
    void changed();

private:
    void refreshCpu();
    void refreshMemory();
    void refreshDisk();
    void refreshCpuTemp();
    void refreshGpu();
    void queryNvidia();
    void notifyChanged();

    double m_cpuUsage = 0.0;
    double m_cpuTemp = -1.0;
    double m_memUsage = 0.0;
    double m_diskUsage = 0.0;
    double m_memUsedGb = 0.0;
    double m_memTotalGb = 0.0;
    double m_gpuUsage = 0.0;
    double m_gpuTemp = -1.0;
    bool m_hasGpu = false;
    QString m_gpuName;

    quint64 m_prevTotal = 0;
    quint64 m_prevIdle = 0;
    bool m_hasNvidiaTool = false;
    bool m_nvidiaQueryActive = false;
    bool m_hasSysGpu = false;
    QString m_sysGpuBusyPath;
    QString m_sysGpuTempPath;
};
