#include "core/sound_test.hpp"
#include <cmath>

namespace {
constexpr double kTwoPi = 6.283185307179586;
constexpr double kLevel = 0.5 * 32767;  // half of full scale
}  // namespace

ChannelGains soundGains(SoundSide side) {
    ChannelGains g;
    g.drcL = side != SoundSide::Right ? 1.f : 0.f;
    g.drcR = side != SoundSide::Left ? 1.f : 0.f;
    return g;
}

std::vector<int16_t> makeTone(Tone tone, int rate) {
    std::vector<int16_t> pcm;
    if (tone == Tone::Beep) {
        const int on = (int)(rate * 0.2);
        pcm.assign((size_t)(rate * 0.4), 0);
        for (int i = 0; i < on; ++i) {
            const double fade = std::fmin(1.0, std::fmin(i, on - i) / (rate * 0.005));  // no clicks
            pcm[i] = (int16_t)(kLevel * fade * std::sin(kTwoPi * 880.0 * i / rate));
        }
    } else {
        // Logarithmic sweep: equal time per octave.
        const int n = rate * 4;
        const double f0 = 100, f1 = 10000, k = std::log(f1 / f0);
        pcm.resize((size_t)n);
        for (int i = 0; i < n; ++i) {
            const double t = (double)i / n;  // 0..1
            const double phase = kTwoPi * f0 * 4.0 * (std::exp(k * t) - 1) / k;
            const double fade = std::fmin(1.0, std::fmin(i, n - i) / (rate * 0.01));
            pcm[i] = (int16_t)(kLevel * fade * std::sin(phase));
        }
    }
    return pcm;
}

bool musicShouldPlay(bool enabled, bool soundTabOpen, bool foreground) {
    return enabled && !soundTabOpen && foreground;
}

std::vector<int16_t> makeClick(int sampleRate) {
    const int n = sampleRate * 35 / 1000;
    std::vector<int16_t> out(n);
    double phase = 0;
    for (int i = 0; i < n; ++i) {
        const double t = (double)i / n;                    // 0..1
        const double freq = 1320 - 330 * t;                // glides down a fourth
        const double env = std::min(1.0, i / (sampleRate * 0.002)) * std::pow(1 - t, 2);  // quick rise, smooth fade
        phase += 2 * M_PI * freq / sampleRate;
        out[i] = (int16_t)(std::sin(phase) * env * 0.15 * 32767);
    }
    return out;
}
