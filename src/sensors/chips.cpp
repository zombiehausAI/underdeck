#include "sensors/chips.h"

#include <cstdlib>
#include <functional>
#include <sensors/sensors.h>

namespace {
// Calls visit for every reading of one kind on every chip.
void each(sensors_feature_type type, sensors_subfeature_type input,
          const std::function<void(const QString &chip, const QString &label, double value)> &visit) {
    int chipNumber = 0;
    while (const sensors_chip_name *chip = sensors_get_detected_chips(nullptr, &chipNumber)) {
        int featureNumber = 0;
        while (const sensors_feature *feature = sensors_get_features(chip, &featureNumber)) {
            const sensors_subfeature *sub = feature->type == type ? sensors_get_subfeature(chip, feature, input) : nullptr;
            double value = 0;
            if (!sub || sensors_get_value(chip, sub->number, &value) != 0) {
                continue;
            }
            char *label = sensors_get_label(chip, feature);
            visit(QString::fromUtf8(chip->prefix), QString::fromUtf8(label), value);
            std::free(label);
        }
    }
}
}

LibChips::LibChips() : m_ready(sensors_init(nullptr) == 0) {}

LibChips::~LibChips() {
    if (m_ready) {
        sensors_cleanup();
    }
}

std::optional<double> LibChips::cpuTemperature() const {
    std::optional<double> result;
    if (m_ready) {
        each(SENSORS_FEATURE_TEMP, SENSORS_SUBFEATURE_TEMP_INPUT,
             [&](const QString &chip, const QString &label, double value) {
                 const bool cpu = chip == QLatin1String("k10temp") || chip == QLatin1String("coretemp");
                 // The first reading is the whole processor on both.
                 if (cpu && (!result || label == QLatin1String("Tctl"))) {
                     result = value;
                 }
             });
    }
    return result;
}

std::optional<double> LibChips::driveTemperature() const {
    std::optional<double> result;
    if (m_ready) {
        each(SENSORS_FEATURE_TEMP, SENSORS_SUBFEATURE_TEMP_INPUT,
             [&](const QString &chip, const QString &label, double value) {
                 if (chip == QLatin1String("nvme") && label == QLatin1String("Composite")) {
                     result = std::max(result.value_or(value), value);
                 }
             });
    }
    return result;
}

QList<Fan> LibChips::fans() const {
    QList<Fan> result;
    if (m_ready) {
        each(SENSORS_FEATURE_FAN, SENSORS_SUBFEATURE_FAN_INPUT,
             [&](const QString &chip, const QString &label, double value) {
                 if (chip != QLatin1String("amdgpu") && value > 0) {
                     result.append({label, value, chip + "/" + label});
                 }
             });
    }
    return result;
}
