#pragma once
#include <cmath>

// Small helpers for short UI animations.

// Fast start, gentle stop. t is clamped to 0..1.
inline float easeOut(float t) {
    t = t < 0.f ? 0.f : t > 1.f ? 1.f : t;
    const float u = 1.f - t;
    return 1.f - u * u * u;
}

inline float lerp(float a, float b, float t) { return a + (b - a) * t; }

// Round to the pixel-art grid so moving things stay crisp.
inline float snapTo(float v, float cell) { return std::round(v / cell) * cell; }

// A timer from 0 to 1 over `duration` seconds.
class Tween {
public:
    explicit Tween(double duration) : duration_(duration) {}
    void start(double now) { start_ = now; }
    float progress(double now) const {
        if (start_ < 0) return 1.f;
        const double t = (now - start_) / duration_;
        return t >= 1 ? 1.f : t <= 0 ? 0.f : (float)t;
    }
    bool running(double now) const { return progress(now) < 1.f; }

private:
    double duration_;
    double start_ = -1;
};
