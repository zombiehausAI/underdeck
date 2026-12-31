#pragma once

#include <QString>
#include <optional>

// What the amdgpu driver says about one card.
struct Gpu {
    std::optional<double> busy, temperature, watts, fanRpm;
    std::optional<quint64> vramTotal, vramUsed; // bytes
};

// The card to show: with more than one, the one with the most video memory, which is the
// discrete one. Empty when there is no card we can read.
std::optional<Gpu> readGpu(const QString &root);
