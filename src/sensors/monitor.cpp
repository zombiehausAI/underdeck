#include "sensors/monitor.h"

#include "sensors/gpu.h"
#include "sensors/nvidia.h"

#include <QStorageInfo>

namespace {
constexpr int kHistory = 180; // three minutes

QString gigabytes(double bytes) {
    return QString::number(bytes / (1024.0 * 1024 * 1024), 'f', bytes < 100.0 * 1024 * 1024 * 1024 ? 1 : 0);
}

double megabytesPerSecond(quint64 now, quint64 before, double seconds) {
    return now >= before && seconds > 0 ? (now - before) / seconds / 1e6 : 0;
}
}

Monitor::Monitor(const Chips &chips, QString root, QObject *parent)
    : QObject(parent), m_chips(chips), m_root(std::move(root)) {
    connect(&m_timer, &QTimer::timeout, this, &Monitor::sample);
    m_timer.start(1000);
    sample();
}

QString Monitor::degrees(double celsius) const {
    return m_fahrenheit ? QStringLiteral("%1 °F").arg(qRound(celsius * 9 / 5 + 32))
                        : QStringLiteral("%1 °C").arg(qRound(celsius));
}

void Monitor::sample() {
    const double seconds = m_since.isValid() ? m_since.restart() / 1000.0 : (m_since.start(), 0);
    m_next.clear();

    const auto cpu = readCpu(m_root);
    if (cpu && m_cpu && cpu->total > m_cpu->total) {
        QStringList detail;
        if (const auto temperature = m_chips.cpuTemperature()) {
            detail << degrees(*temperature);
        }
        if (const auto clock = readClockGhz(m_root)) {
            detail << QStringLiteral("%1 GHz").arg(*clock, 0, 'f', 1);
        }
        add("cpu", "CPU", 100.0 * (cpu->busy - m_cpu->busy) / (cpu->total - m_cpu->total), "%",
            detail.join(" · "), true);
    }
    m_cpu = cpu;

    auto gpu = readGpu(m_root);
    if (!gpu && m_root.isEmpty()) {
        gpu = readNvidia();
    }
    if (gpu) {
        QStringList detail;
        if (gpu->temperature) {
            detail << degrees(*gpu->temperature);
        }
        if (gpu->watts) {
            detail << QStringLiteral("%1 W").arg(qRound(*gpu->watts));
        }
        if (gpu->fanRpm) {
            detail << QStringLiteral("%1 rpm").arg(qRound(*gpu->fanRpm));
        }
        if (gpu->busy) {
            add("gpu", "GPU", *gpu->busy, "%", detail.join(" · "), true);
        }
        if (gpu->vramTotal && gpu->vramUsed) {
            add("vram", "Video memory", 100.0 * *gpu->vramUsed / *gpu->vramTotal, "%",
                QStringLiteral("%1 of %2 GB").arg(gigabytes(*gpu->vramUsed), gigabytes(*gpu->vramTotal)), true);
        }
    }

    if (const auto memory = readMemory(m_root)) {
        add("ram", "Memory", 100.0 * memory->used / memory->total, "%",
            QStringLiteral("%1 of %2 GB").arg(gigabytes(memory->used), gigabytes(memory->total)), true);
    }

    const auto network = readNetwork(m_root);
    if (network && m_network) {
        add("net", "Network", megabytesPerSecond(network->in, m_network->in, seconds), "MB/s",
            QStringLiteral("↑ %1 MB/s").arg(megabytesPerSecond(network->out, m_network->out, seconds), 0, 'f', 1), false);
    }
    m_network = network;

    const QStorageInfo storage(m_root + "/");
    const auto disks = readDisks(m_root);
    if (storage.isValid() && storage.bytesTotal() > 0) {
        QStringList detail{QStringLiteral("%1 GB free").arg(gigabytes(storage.bytesAvailable()))};
        if (const auto temperature = m_chips.driveTemperature()) {
            detail << degrees(*temperature);
        }
        if (disks && m_disks) {
            detail << QStringLiteral("%1 MB/s").arg(megabytesPerSecond(disks->in + disks->out,
                                                    m_disks->in + m_disks->out, seconds), 0, 'f', 1);
        }
        add("disk", "Disk", 100.0 - 100.0 * storage.bytesAvailable() / storage.bytesTotal(), "%",
            detail.join(" · "), true);
    }
    m_disks = disks;

    const QList<Fan> fans = m_chips.fans();
    if (!fans.isEmpty()) {
        QStringList others;
        for (const Fan &fan : fans.mid(1, 3)) {
            others << QStringLiteral("%1 %2").arg(fan.name).arg(qRound(fan.rpm));
        }
        add("fans", fans.first().name, fans.first().rpm, "rpm", others.join(" · "), false);
    }

    if (m_next != m_ids) {
        m_ids = m_next;
        emit idsChanged();
    }
    emit sampled();
}

void Monitor::add(const QString &id, const QString &name, double value, const QString &unit, const QString &detail,
                  bool percent) {
    QVariantList &history = m_history[id];
    history.append(value);
    if (history.size() > kHistory) {
        history.removeFirst();
    }
    double ceiling = 100;
    if (!percent) {
        ceiling = 1;
        for (const QVariant &old : std::as_const(history)) {
            ceiling = std::max(ceiling, old.toDouble() * 1.2);
        }
    }
    m_next.append(id);
    m_readings[id] = QVariantMap{{"name", name},   {"value", value},     {"unit", unit},
                                 {"detail", detail}, {"history", history}, {"ceiling", ceiling}};
}
