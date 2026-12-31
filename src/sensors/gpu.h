#pragma once

#include <QList>
#include <QString>
#include <optional>

// What the amdgpu driver says about one card.
struct Gpu {
    std::optional<double> busy, temperature, watts, fanRpm;
    std::optional<quint64> vramTotal, vramUsed; // bytes
};

// The cards the amdgpu driver offers, and how much video memory each has.
struct GpuCard {
    QString key; // card0, card1, ...
    quint64 vram = 0;
};
QList<GpuCard> gpuCards(const QString &root);
// The named card; without a name, the one with the most video memory, which is the discrete
// one. Empty when there is no card we can read.
std::optional<Gpu> readGpu(const QString &root, const QString &card = {});
// Which to show: the user's choice if it is still there, else the card with the most video
// memory, NVIDIA's ("nvidia") included. A processor's own graphics must not hide it.
QString chooseGpu(const QList<GpuCard> &amd, quint64 nvidiaVram, const QString &wanted);
// Intel's graphics say no more than how fast they are running, in MHz.
struct IntelClock {
    double now = 0, most = 0;
};
std::optional<IntelClock> readIntel(const QString &root);
