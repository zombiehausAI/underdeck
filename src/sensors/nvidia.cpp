#include "sensors/nvidia.h"

#include <QLibrary>

namespace {
// The few declarations needed, so building does not require NVIDIA's header.
using Device = void *;
struct Utilization {
    unsigned int gpu, memory;
};
struct MemoryInfo {
    unsigned long long total, free, used;
};

struct Nvml {
    int (*init)() = nullptr;
    int (*device)(unsigned int, Device *) = nullptr;
    int (*utilization)(Device, Utilization *) = nullptr;
    int (*memory)(Device, MemoryInfo *) = nullptr;
    int (*temperature)(Device, int, unsigned int *) = nullptr;
    int (*power)(Device, unsigned int *) = nullptr; // milliwatts
    Device first = nullptr;

    Nvml() {
        QLibrary library(QStringLiteral("nvidia-ml"), 1);
        if (!library.load()) {
            return;
        }
        const auto find = [&](auto &function, const char *name) {
            function = reinterpret_cast<std::remove_reference_t<decltype(function)>>(library.resolve(name));
        };
        find(init, "nvmlInit_v2");
        find(device, "nvmlDeviceGetHandleByIndex_v2");
        find(utilization, "nvmlDeviceGetUtilizationRates");
        find(memory, "nvmlDeviceGetMemoryInfo");
        find(temperature, "nvmlDeviceGetTemperature");
        find(power, "nvmlDeviceGetPowerUsage");
        if (!init || !device || init() != 0 || device(0, &first) != 0) {
            first = nullptr;
        }
    }
};
}

std::optional<Gpu> readNvidia() {
    static const Nvml nvml;
    if (!nvml.first) {
        return std::nullopt;
    }
    Gpu gpu;
    Utilization use{};
    if (nvml.utilization && nvml.utilization(nvml.first, &use) == 0) {
        gpu.busy = use.gpu;
    }
    MemoryInfo memory{};
    if (nvml.memory && nvml.memory(nvml.first, &memory) == 0) {
        gpu.vramTotal = memory.total;
        gpu.vramUsed = memory.used;
    }
    unsigned int value = 0;
    if (nvml.temperature && nvml.temperature(nvml.first, 0, &value) == 0) {
        gpu.temperature = value;
    }
    if (nvml.power && nvml.power(nvml.first, &value) == 0) {
        gpu.watts = value / 1000.0;
    }
    return gpu;
}
