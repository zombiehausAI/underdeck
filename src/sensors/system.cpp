#include "sensors/system.h"

#include <QDir>
#include <QFile>

QByteArray readFile(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

std::optional<quint64> readNumber(const QString &path) {
    bool ok = false;
    const quint64 value = readFile(path).trimmed().toULongLong(&ok);
    return ok ? std::optional(value) : std::nullopt;
}

std::optional<CpuTimes> readCpu(const QString &root) {
    const QList<QByteArray> fields = readFile(root + "/proc/stat").split('\n').value(0).simplified().split(' ');
    if (fields.size() < 9 || fields.at(0) != "cpu") {
        return std::nullopt;
    }
    CpuTimes times;
    // user, nice, system, idle, iowait, irq, softirq, steal. Guest time is already in user.
    for (int i = 1; i <= 8; ++i) {
        times.total += fields.at(i).toULongLong();
    }
    times.busy = times.total - fields.at(4).toULongLong() - fields.at(5).toULongLong();
    return times;
}

std::optional<double> readClockGhz(const QString &root) {
    const QDir cpus(root + "/sys/devices/system/cpu");
    quint64 fastest = 0;
    for (const QString &name : cpus.entryList({"cpu[0-9]*"}, QDir::Dirs)) {
        fastest = std::max(fastest, readNumber(cpus.filePath(name + "/cpufreq/scaling_cur_freq")).value_or(0));
    }
    return fastest ? std::optional(fastest / 1e6) : std::nullopt;
}

std::optional<Memory> readMemory(const QString &root) {
    quint64 total = 0, available = 0;
    for (const QByteArray &line : readFile(root + "/proc/meminfo").split('\n')) {
        const QList<QByteArray> fields = line.simplified().split(' ');
        if (fields.size() < 2) {
            continue;
        }
        if (fields.at(0) == "MemTotal:") {
            total = fields.at(1).toULongLong() * 1024;
        } else if (fields.at(0) == "MemAvailable:") {
            available = fields.at(1).toULongLong() * 1024;
        }
    }
    if (!total || available > total) {
        return std::nullopt;
    }
    return Memory{total, total - available};
}

std::optional<Traffic> readNetwork(const QString &root) {
    const QDir net(root + "/sys/class/net");
    Traffic sum;
    bool found = false;
    for (const QString &name : net.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        // Bridges, tunnels and loopback have no device and would count traffic twice.
        if (!QFile::exists(net.filePath(name + "/device"))) {
            continue;
        }
        sum.in += readNumber(net.filePath(name + "/statistics/rx_bytes")).value_or(0);
        sum.out += readNumber(net.filePath(name + "/statistics/tx_bytes")).value_or(0);
        found = true;
    }
    return found ? std::optional(sum) : std::nullopt;
}

std::optional<Traffic> readDisks(const QString &root) {
    Traffic sum;
    bool found = false;
    for (const QByteArray &line : readFile(root + "/proc/diskstats").split('\n')) {
        const QList<QByteArray> fields = line.simplified().split(' ');
        // Only drives with a device behind them: no partitions, dm or zram.
        if (fields.size() < 10 || !QFile::exists(root + "/sys/block/" + fields.at(2) + "/device")) {
            continue;
        }
        sum.in += fields.at(5).toULongLong() * 512;
        sum.out += fields.at(9).toULongLong() * 512;
        found = true;
    }
    return found ? std::optional(sum) : std::nullopt;
}
