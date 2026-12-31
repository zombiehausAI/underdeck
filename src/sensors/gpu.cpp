#include "sensors/gpu.h"

#include "sensors/system.h"

#include <QDir>
#include <QRegularExpression>

namespace {
std::optional<double> scaled(std::optional<quint64> value, double divisor) {
    return value ? std::optional(*value / divisor) : std::nullopt;
}
}

std::optional<Gpu> readGpu(const QString &root) {
    const QDir drm(root + "/sys/class/drm");
    static const QRegularExpression card(QStringLiteral("^card\\d+$"));
    QString best;
    quint64 most = 0;
    for (const QString &name : drm.entryList(QDir::Dirs | QDir::NoDotAndDotDot).filter(card)) {
        const QString device = drm.filePath(name + "/device");
        const quint64 vram = readNumber(device + "/mem_info_vram_total").value_or(0);
        if (vram > most) {
            most = vram;
            best = device;
        }
    }
    if (best.isEmpty()) {
        return std::nullopt;
    }
    Gpu gpu;
    gpu.busy = scaled(readNumber(best + "/gpu_busy_percent"), 1);
    gpu.vramTotal = most;
    gpu.vramUsed = readNumber(best + "/mem_info_vram_used");
    const QDir hwmon(best + "/hwmon");
    const QString sensors = hwmon.filePath(hwmon.entryList({"hwmon*"}, QDir::Dirs).value(0));
    gpu.temperature = scaled(readNumber(sensors + "/temp1_input"), 1000);
    auto power = readNumber(sensors + "/power1_average");
    gpu.watts = scaled(power ? power : readNumber(sensors + "/power1_input"), 1e6);
    gpu.fanRpm = scaled(readNumber(sensors + "/fan1_input"), 1);
    return gpu;
}
