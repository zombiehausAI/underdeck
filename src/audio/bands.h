#pragma once

#include <QList>
#include <vector>

// How loud each of some bands of pitch is, low to high, as 0 to 1. The samples must be a
// power of two in number.
QList<double> bandLevels(const std::vector<float> &samples, int rate, int bands);
