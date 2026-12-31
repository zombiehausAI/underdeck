#include "sensors/monitor.h"

#include "sensors/drives.h"

#include "sensors/gpu.h"
#include "sensors/nvidia.h"

#include <QSettings>
#include <QFileInfo>
#include <QStorageInfo>

namespace {
constexpr int kHistory = 180; // three minutes

QSettings settings() {
    return QSettings(QStringLiteral("underdeck"), QStringLiteral("underdeck"));
}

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

    if (const auto gpu = graphics()) {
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

    // Only where there is no card that says more.
    if (const auto intel = m_next.contains("gpu") ? std::nullopt : readIntel(m_root)) {
        add("gpu", "GPU clock", intel->now, "MHz", QStringLiteral("of %1 MHz").arg(qRound(intel->most)), false);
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

    sampleDisk(seconds);

    sampleFans();

    if (m_next != m_ids) {
        m_ids = m_next;
        emit idsChanged();
    }
    emit sampled();
}

void Monitor::sampleDisk(double seconds) {
    const QString chosen = chosenDrive();
    // The chosen drive may be unplugged, leaving only the folder it was mounted on.
    QStorageInfo storage(m_root + chosen);
    const bool there = chosen != "/" && storage.isValid() && storage.rootPath() == chosen;
    if (!there) {
        storage.setPath(m_root + "/");
    }
    const QString shown = there ? chosen : QStringLiteral("/");
    m_drives.clear();
    if (m_root.isEmpty()) {
        for (const Mount &mount : mountedDrives(shown)) {
            m_drives << QVariantMap{{"key", mount.path}, {"label", mount.name + " (" + mount.path + ")"},
                                    {"current", mount.path == shown}};
        }
    }
    const auto disks = readDisks(m_root);
    if (storage.isValid() && storage.bytesTotal() > 0) {
        QStringList detail{QStringLiteral("%1 GB free").arg(gigabytes(storage.bytesAvailable()))};
        auto temperature = blockTemperature(m_root, QFileInfo(QString::fromUtf8(storage.device())).canonicalFilePath());
        if (!temperature) {
            temperature = m_chips.driveTemperature();
        }
        if (temperature) {
            detail << degrees(*temperature);
        }
        if (disks && m_disks) {
            detail << QStringLiteral("%1 MB/s").arg(megabytesPerSecond(disks->in + disks->out,
                                                    m_disks->in + m_disks->out, seconds), 0, 'f', 1);
        }
        const QString name = shown == "/" ? QStringLiteral("Disk")
            : shown == "/home" ? QStringLiteral("Home") : QFileInfo(shown).fileName();
        add("disk", name, 100.0 - 100.0 * storage.bytesAvailable() / storage.bytesTotal(), "%",
            detail.join(" · "), true);
    }
    m_disks = disks;
}

void Monitor::chooseDisk(const QString &mount) {
    settings().setValue("sensors/disk", mount);
    sample();
}

std::optional<Gpu> Monitor::graphics() {
    const QList<GpuCard> amd = gpuCards(m_root);
    // NVIDIA's library speaks for the real machine only, never for a test's.
    const auto nvidia = m_root.isEmpty() ? readNvidia() : std::nullopt;
    const quint64 theirs = nvidia ? nvidia->vramTotal.value_or(1) : 0;
    const QString chosen = chooseGpu(amd, theirs, settings().value("sensors/gpu").toString());
    m_cards.clear();
    const auto offer = [&](const QString &key, const QString &maker, quint64 vram) {
        m_cards << QVariantMap{{"key", key}, {"label", maker + " · " + gigabytes(vram) + " GB"},
                               {"current", key == chosen}};
    };
    for (const GpuCard &card : amd) {
        offer(card.key, "AMD", card.vram);
    }
    if (nvidia) {
        offer("nvidia", "NVIDIA", theirs);
    }
    return chosen == QLatin1String("nvidia") ? nvidia : readGpu(m_root, chosen);
}

void Monitor::sampleFans() {
    const QVariantMap names = settings().value("sensors/fanNames").toMap();
    m_fans.clear();
    for (const Fan &fan : m_chips.fans()) {
        m_fans << QVariantMap{{"key", fan.key}, {"name", names.value(fan.key, fan.name)}, {"rpm", fan.rpm}};
    }
    if (m_fans.isEmpty()) {
        return;
    }
    QStringList others;
    for (const QVariant &value : m_fans.mid(1, 3)) {
        const QVariantMap fan = value.toMap();
        others << QStringLiteral("%1 %2").arg(fan.value("name").toString()).arg(qRound(fan.value("rpm").toDouble()));
    }
    const QVariantMap first = m_fans.first().toMap();
    add("fans", first.value("name").toString(), first.value("rpm").toDouble(), "rpm", others.join(" · "), false);
}

void Monitor::renameFan(const QString &key, const QString &name) {
    QVariantMap names = settings().value("sensors/fanNames").toMap();
    const QString words = name.simplified().left(40);
    words.isEmpty() ? void(names.remove(key)) : void(names.insert(key, words));
    settings().setValue("sensors/fanNames", names);
    sample();
}

void Monitor::chooseCard(const QString &key) {
    settings().setValue("sensors/gpu", key);
    sample();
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
