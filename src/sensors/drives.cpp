#include "sensors/drives.h"

#include "sensors/system.h"

#include <QDir>
#include <QFileInfo>
#include <QSettings>
#include <QStorageInfo>
#include <algorithm>

std::optional<double> blockTemperature(const QString &root, const QString &device) {
    // /sys/class/block/<partition> is a link into its disk's folder.
    QString block = QFileInfo(root + "/sys/class/block/" + QFileInfo(device).fileName()).canonicalFilePath();
    if (block.isEmpty()) {
        return std::nullopt;
    }
    if (QFile::exists(block + "/partition")) {
        block = QFileInfo(block).path();
    }
    // NVMe drives list their sensor straight under the device, SATA ones a folder deeper.
    for (const QString &folder : {block + "/device", block + "/device/hwmon"}) {
        for (const QString &name : QDir(folder).entryList({"hwmon*"}, QDir::Dirs)) {
            if (const auto value = readNumber(folder + "/" + name + "/temp1_input")) {
                return *value / 1000.0;
            }
        }
    }
    return std::nullopt;
}

QString chosenDrive() {
    return QSettings(QStringLiteral("underdeck"), QStringLiteral("underdeck")).value("sensors/disk", "/").toString();
}

QList<Mount> mountedDrives(const QString &first) {
    QList<QStorageInfo> volumes = QStorageInfo::mountedVolumes();
    // Those that matter most go first, so that they win over others on the same device.
    const auto rank = [&](const QStorageInfo &one) {
        const QString path = one.rootPath();
        return path == first ? 0 : path == "/home" ? 1 : path == "/" ? 2 : 3;
    };
    std::stable_sort(volumes.begin(), volumes.end(),
                     [&](const QStorageInfo &a, const QStorageInfo &b) { return rank(a) < rank(b); });
    QList<Mount> mounts;
    QStringList seen;
    for (const QStorageInfo &storage : std::as_const(volumes)) {
        const QString device = QString::fromUtf8(storage.device()), path = storage.rootPath();
        if (!storage.isValid() || storage.bytesTotal() <= 0 || !device.startsWith("/dev/")
            || device.startsWith("/dev/loop") || path.startsWith("/boot") || path.startsWith("/efi")
            || (seen.contains(device) && path != "/" && path != "/home")) {
            continue;
        }
        seen << device;
        const QString name = !storage.name().isEmpty() ? storage.name()
            : path == "/" ? QStringLiteral("System") : path == "/home" ? QStringLiteral("Home")
            : QFileInfo(path).fileName();
        mounts << Mount{path, device, name, storage.bytesTotal(), storage.bytesAvailable()};
    }
    return mounts;
}

Drives::Drives(QObject *parent) : QObject(parent) {
    m_timer.setInterval(10000);
    connect(&m_timer, &QTimer::timeout, this, &Drives::read);
}

void Drives::watch(bool on) {
    m_watchers = std::max(0, m_watchers + (on ? 1 : -1));
    if (m_watchers && !m_timer.isActive()) {
        m_timer.start();
        read();
    } else if (!m_watchers) {
        m_timer.stop();
    }
}

void Drives::read() {
    QVariantList rows;
    const QString chosen = chosenDrive();
    for (const Mount &mount : mountedDrives(chosen)) {
        QString detail = QString("%1 GB free of %2 GB").arg(mount.free / 1e9, 0, 'f', 0).arg(mount.total / 1e9, 0, 'f', 0);
        if (const auto temperature = blockTemperature({}, QFileInfo(mount.device).canonicalFilePath())) {
            detail += QString(" · %1 °C").arg(qRound(*temperature));
        }
        rows << QVariantMap{{"title", mount.name}, {"detail", detail},
                            {"short", QString("%1 GB free").arg(mount.free / 1e9, 0, 'f', 0)},
                            {"mount", mount.path}, {"current", mount.path == chosen},
                            {"share", 1.0 - double(mount.free) / mount.total}};
    }
    if (rows != m_rows) {
        m_rows = rows;
        emit changed();
    }
}
