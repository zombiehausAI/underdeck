#pragma once

#include <QString>
#include <optional>

// Readers for /proc and /sys. Each takes the filesystem root, so tests can fake one.
// A reading that cannot be had is empty, never zero.
struct CpuTimes {
    quint64 busy = 0;
    quint64 total = 0;
};

struct Memory {
    quint64 total = 0; // bytes
    quint64 used = 0;
};

struct Traffic {
    quint64 in = 0; // bytes since boot
    quint64 out = 0;
};

QByteArray readFile(const QString &path);
std::optional<quint64> readNumber(const QString &path);
std::optional<CpuTimes> readCpu(const QString &root);
std::optional<double> readClockGhz(const QString &root); // the fastest core
std::optional<Memory> readMemory(const QString &root);
std::optional<Traffic> readNetwork(const QString &root); // real interfaces only
std::optional<Traffic> readDisks(const QString &root);   // whole drives: in = read, out = written
