#pragma once

#include <QList>
#include <vector>

// How loud each of some bands of pitch is, low to high, as 0 to 1. The samples must be a
// power of two in number.
QList<double> bandLevels(const std::vector<float> &samples, int rate, int bands);

// The shape of the sound itself, as that many points from -1 to 1. It starts where the
// sound next rises through zero, so that a steady note holds still, and quiet music is
// drawn larger.
QList<double> waveform(const std::vector<float> &samples, int points);
