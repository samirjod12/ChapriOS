#include "SysInfo.h"

#include <QDir>
#include <QFile>
#include <QProcess>
#include <QStorageInfo>
#include <QTextStream>
#include <QThread>

#include <csignal>
#include <sys/utsname.h>
#include <unistd.h>

namespace chapri {

SysInfoReader::SysInfoReader() {
    readTelemetry();
}

SystemTelemetry SysInfoReader::readTelemetry() {
    SystemTelemetry info;
    info.cpuCores = QThread::idealThreadCount();
    if (info.cpuCores < 1) info.cpuCores = 1;

    struct utsname uts{};
    if (uname(&uts) == 0) {
        info.kernel = QString::fromLocal8Bit(uts.release);
        info.arch = QString::fromLocal8Bit(uts.machine);
        info.hostname = QString::fromLocal8Bit(uts.nodename);
    }

    info.username = qEnvironmentVariable("USER", "chapri");
    if (info.username.isEmpty()) info.username = "chapri";

    QFile statFile("/proc/stat");
    if (statFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        const QString line = QString::fromUtf8(statFile.readLine());
        const QStringList parts = line.split(' ', Qt::SkipEmptyParts);
        if (parts.size() >= 5 && parts[0] == "cpu") {
            unsigned long long user = parts[1].toULongLong();
            unsigned long long nice = parts[2].toULongLong();
            unsigned long long sys = parts[3].toULongLong();
            unsigned long long idle = parts[4].toULongLong();
            unsigned long long iowait = parts.size() > 5 ? parts[5].toULongLong() : 0;
            unsigned long long irq = parts.size() > 6 ? parts[6].toULongLong() : 0;
            unsigned long long softirq = parts.size() > 7 ? parts[7].toULongLong() : 0;

            unsigned long long totalIdle = idle + iowait;
            unsigned long long totalAll = user + nice + sys + totalIdle + irq + softirq;

            if (prevTotal_ > 0 && totalAll > prevTotal_) {
                unsigned long long diffTotal = totalAll - prevTotal_;
                unsigned long long diffIdle = totalIdle - prevIdle_;
                int pct = static_cast<int>(((diffTotal - diffIdle) * 100ULL) / diffTotal);
                info.cpuPercent = qBound(1, pct, 100);
            } else {
                info.cpuPercent = 6;
            }
            prevTotal_ = totalAll;
            prevIdle_ = totalIdle;
        }
    }

    QFile memFile("/proc/meminfo");
    if (memFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        unsigned long long memTotalKb = 0;
        unsigned long long memAvailKb = 0;
        while (!memFile.atEnd()) {
            const QString line = QString::fromUtf8(memFile.readLine());
            if (line.startsWith("MemTotal:")) {
                memTotalKb = line.split(' ', Qt::SkipEmptyParts).value(1).toULongLong();
            } else if (line.startsWith("MemAvailable:")) {
                memAvailKb = line.split(' ', Qt::SkipEmptyParts).value(1).toULongLong();
            }
        }
        info.totalMemGb = static_cast<double>(memTotalKb) / (1024.0 * 1024.0);
        info.usedMemGb = static_cast<double>(memTotalKb > memAvailKb ? (memTotalKb - memAvailKb) : 0) / (1024.0 * 1024.0);
    }

    QStorageInfo rootStorage = QStorageInfo::root();
    if (rootStorage.isValid() && rootStorage.bytesTotal() > 0) {
        const double gb = 1024.0 * 1024.0 * 1024.0;
        info.totalDiskGb = static_cast<double>(rootStorage.bytesTotal()) / gb;
        qint64 used = rootStorage.bytesTotal() - rootStorage.bytesAvailable();
        info.usedDiskGb = static_cast<double>(used > 0 ? used : 0) / gb;
    }

    QFile upFile("/proc/uptime");
    if (upFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        const double sec = QString::fromUtf8(upFile.readAll()).split(' ', Qt::SkipEmptyParts).value(0).toDouble();
        const int mins = static_cast<int>(sec) / 60;
        const int hrs = mins / 60;
        info.uptime = QString("%1h %2m").arg(hrs).arg(mins % 60);
    }

    info.prettyOs = "Chapri OS · Debian Linux";
    QFile osFile("/etc/os-release");
    if (osFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        info.osRelease = QString::fromUtf8(osFile.readAll()).trimmed();
        for (const QString& ln : info.osRelease.split('\n')) {
            if (ln.startsWith("PRETTY_NAME=")) {
                QString v = ln.mid(12).trimmed();
                v.remove('"');
                if (!v.isEmpty()) info.prettyOs = v;
            }
        }
    }

    {
        QProcess ipProc;
        ipProc.start("hostname", {"-I"});
        if (ipProc.waitForFinished(400)) {
            const QStringList ips = QString::fromUtf8(ipProc.readAllStandardOutput()).trimmed().split(' ', Qt::SkipEmptyParts);
            for (const QString& ip : ips) {
                if (ip.contains('.')) {
                    info.localIp = ip;
                    break;
                }
            }
        }
        QDir netDir("/sys/class/net");
        for (const QString& ifName : netDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
            if (ifName == "lo") continue;
            if (QFileInfo::exists("/sys/class/net/" + ifName + "/wireless")) {
                info.wifiName = "Wi-Fi (" + ifName + ")";
                break;
            }
        }
    }
    if (info.localIp.isEmpty()) info.localIp = "127.0.0.1";
    if (info.wifiName.isEmpty()) info.wifiName = "Wired / VirtIO Ethernet";

    return info;
}

QVector<ProcessEntry> SysInfoReader::readProcesses(int limit) {
    QVector<ProcessEntry> list;
    QProcess proc;
    proc.start("ps", {"-eo", "pid,user,pcpu,rss,comm", "--sort=-pcpu", "--no-headers"});
    if (!proc.waitForFinished(1500)) {
        return list;
    }

    const QString out = QString::fromUtf8(proc.readAllStandardOutput());
    const QStringList lines = out.split('\n', Qt::SkipEmptyParts);
    for (const QString& line : lines) {
        if (list.size() >= limit) break;
        const QStringList cols = line.trimmed().split(' ', Qt::SkipEmptyParts);
        if (cols.size() < 5) continue;
        ProcessEntry entry;
        entry.pid = cols[0].toInt();
        entry.user = cols[1];
        entry.cpuPercent = cols[2].toDouble();
        const long rssKb = cols[3].toLong();
        entry.memText = rssKb >= 1024
            ? QString("%1 MB").arg(rssKb / 1024)
            : QString("%1 KB").arg(rssKb);
        entry.name = cols.mid(4).join(' ');
        list.push_back(entry);
    }
    return list;
}

QString SysInfoReader::readKernelModules() {
    QFile f("/proc/modules");
    if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return QString::fromUtf8(f.readAll());
    }
    return {};
}

bool SysInfoReader::terminateProcess(int pid) {
    if (pid <= 1) return false;
    return ::kill(static_cast<pid_t>(pid), SIGTERM) == 0;
}

} // namespace chapri
