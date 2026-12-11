#pragma once

#include <QString>
#include <QVector>

namespace chapri {

struct ProcessEntry {
    int pid = 0;
    QString user;
    QString name;
    double cpuPercent = 0.0;
    QString memText;
};

struct SystemTelemetry {
    int cpuPercent = 0;
    int cpuCores = 1;
    double totalMemGb = 0.0;
    double usedMemGb = 0.0;
    double totalDiskGb = 0.0;
    double usedDiskGb = 0.0;
    QString kernel;
    QString arch;
    QString hostname;
    QString username;
    QString uptime;
    QString osRelease;
    QString prettyOs;
    QString localIp;
    QString wifiName;
};

class SysInfoReader {
public:
    SysInfoReader();
    SystemTelemetry readTelemetry();
    QVector<ProcessEntry> readProcesses(int limit = 40);
    QString readKernelModules();
    bool terminateProcess(int pid);

private:
    unsigned long long prevIdle_ = 0;
    unsigned long long prevTotal_ = 0;
};

} // namespace chapri
