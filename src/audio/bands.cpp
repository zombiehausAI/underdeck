#include "audio/bands.h"

#include <algorithm>
#include <cmath>
#include <complex>
#include <numbers>

namespace {
// The fast Fourier transform, in place.
void transform(std::vector<std::complex<float>> &v) {
    const size_t n = v.size();
    for (size_t i = 1, j = 0; i < n; ++i) {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) {
            j ^= bit;
        }
        j ^= bit;
        if (i < j) {
            std::swap(v[i], v[j]);
        }
    }
    for (size_t half = 1; half < n; half *= 2) {
        const std::complex<float> turn = std::polar(1.0f, -std::numbers::pi_v<float> / half);
        for (size_t start = 0; start < n; start += 2 * half) {
            std::complex<float> w = 1;
            for (size_t i = start; i < start + half; ++i, w *= turn) {
                const std::complex<float> other = v[i + half] * w;
                v[i + half] = v[i] - other;
                v[i] += other;
            }
        }
    }
}
}

QList<double> bandLevels(const std::vector<float> &samples, int rate, int bands) {
    const size_t n = samples.size();
    std::vector<std::complex<float>> v(n);
    for (size_t i = 0; i < n; ++i) {
        // Fading the ends keeps one pitch from smearing over all of them.
        v[i] = samples[i] * (0.5f - 0.5f * std::cos(2 * std::numbers::pi_v<float> * i / (n - 1)));
    }
    transform(v);
    QList<double> out;
    const double low = 50, high = 14000;
    for (int b = 0; b < bands; ++b) {
        // Evenly spaced as the ear hears: by ratio, not by difference.
        const size_t from = std::max<size_t>(1, size_t(low * std::pow(high / low, double(b) / bands) * n / rate));
        const size_t to = std::max(from + 1, size_t(low * std::pow(high / low, double(b + 1) / bands) * n / rate));
        double peak = 0;
        for (size_t i = from; i < to && i < n / 2; ++i) {
            peak = std::max(peak, double(std::abs(v[i])) * 4 / n);
        }
        const double db = peak > 0 ? 20 * std::log10(peak) : -100;
        out << std::clamp((db + 60) / 54, 0.0, 1.0);
    }
    return out;
}

QList<double> waveform(const std::vector<float> &samples, int points) {
    const size_t shown = samples.size() / 2; // the other half is room to find the start
    if (points < 2 || shown < size_t(points)) {
        return {};
    }
    size_t start = samples.size() - shown;
    for (size_t i = 1; i <= samples.size() - shown; ++i) {
        if (samples[i - 1] < 0 && samples[i] >= 0) {
            start = i;
            break;
        }
    }
    float peak = 0.1f; // silence and hiss stay small
    for (size_t i = start; i < start + shown; ++i) {
        peak = std::max(peak, std::abs(samples[i]));
    }
    QList<double> out;
    const size_t each = shown / points;
    for (int p = 0; p < points; ++p) {
        double sum = 0; // averaging takes the fuzz off high notes
        for (size_t i = 0; i < each; ++i) {
            sum += samples[start + p * each + i];
        }
        out << std::clamp(sum / each / peak, -1.0, 1.0);
    }
    return out;
}
