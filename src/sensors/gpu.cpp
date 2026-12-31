#include "sensors/gpu.h"

#include "sensors/system.h"

#include <QDir>
#include <QRegularExpression>

namespace {
std::optional<double> scaled(std::optional<quint64> value, double divisor) {
    return value ? std::optional(*value / divisor) : std::nullopt;
}
}

QList<GpuCard> gpuCards(const QString &root) {
    const QDir drm(root + "/sys/class/drm");
    static const QRegularExpression card(QStringLiteral("^card\\d+$"));
    QList<GpuCard> cards;
    for (const QString &name : drm.entryList(QDir::Dirs | QDir::NoDotAndDotDot).filter(card)) {
        const quint64 vram = readNumber(drm.filePath(name + "/device/mem_info_vram_total")).value_or(0);
        if (vram) {
            cards.append({name, vram});
        }
    }
    return cards;
}

QString chooseGpu(const QList<GpuCard> &amd, quint64 nvidiaVram, const QString &wanted) {
    QString best;
    quint64 most = 0;
    for (const GpuCard &card : amd) {
        if (card.key == wanted) {
            return wanted;
        }
        if (card.vram > most) {
            most = card.vram;
            best = card.key;
        }
    }
    return nvidiaVram && (wanted == QLatin1String("nvidia") || nvidiaVram >= most) ? QStringLiteral("nvidia") : best;
}

std::optional<Gpu> readGpu(const QString &root, const QString &card) {
    const QString name = card.isEmpty() ? chooseGpu(gpuCards(root), 0, {}) : card;
    const QString best = root + "/sys/class/drm/" + name + "/device";
    const quint64 most = name.isEmpty() ? 0 : readNumber(best + "/mem_info_vram_total").value_or(0);
    if (!most) {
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

std::optional<IntelClock> readIntel(const QString &root) {
    const QDir drm(root + "/sys/class/drm");
    for (const QString &name : drm.entryList({"card?"}, QDir::Dirs | QDir::NoDotAndDotDot)) {
        const QString card = drm.filePath(name);
        if (readFile(card + "/device/vendor").trimmed() != "0x8086") {
            continue;
        }
        // The older driver (i915) first, then the newer one (xe).
        for (const auto &[now, most] : {std::pair{"/gt_cur_freq_mhz", "/gt_max_freq_mhz"},
                                        std::pair{"/device/tile0/gt0/freq0/cur_freq", "/device/tile0/gt0/freq0/max_freq"}}) {
            const auto current = readNumber(card + now), top = readNumber(card + most);
            if (current && top && *top) {
                return IntelClock{double(*current), double(*top)};
            }
        }
    }
    return std::nullopt;
}
