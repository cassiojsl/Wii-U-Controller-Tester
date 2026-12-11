#include "core/mic_level.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>

MicLevel micLevel(const int16_t* ring, int size, int start, int count) {
    MicLevel m;
    if (count <= 0 || size <= 0) return m;
    double sum = 0;
    int peak = 0;
    for (int i = 0; i < count; ++i) {
        const int v = ring[(start + i) % size];
        sum += (double)v * v;
        peak = std::max(peak, std::abs(v));
    }
    m.rms = (float)(std::sqrt(sum / count) / 32767.0);
    m.peak = peak / 32767.f;
    return m;
}

float micMeter(float rms) {
    if (rms <= 0) return 0;
    const float db = 20 * std::log10(rms);
    return std::fmin(1.f, std::fmax(0.f, (db + 60) / 60));
}
