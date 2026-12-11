#include "core/screen_test.hpp"
#include <cmath>

bool screenStepIsRainbow(int step) { return step == kScreenSteps - 1; }

ScreenRgb screenColor(int step, double t) {
    static const ScreenRgb solid[kScreenSteps - 1] = {
        {255, 255, 255}, {255, 0, 0}, {0, 255, 0}, {0, 0, 255}, {128, 128, 128}, {0, 0, 0},
    };
    if (step >= 0 && step < kScreenSteps - 1) return solid[step];
    // Rainbow: hue turns once every 4 seconds.
    const double h = std::fmod(t / 4.0, 1.0) * 6.0;
    const double x = 1.0 - std::fabs(std::fmod(h, 2.0) - 1.0);
    double r = 0, g = 0, b = 0;
    switch ((int)h) {
    case 0: r = 1; g = x; break;
    case 1: r = x; g = 1; break;
    case 2: g = 1; b = x; break;
    case 3: g = x; b = 1; break;
    case 4: r = x; b = 1; break;
    default: r = 1; b = x; break;
    }
    return {(unsigned char)(r * 255), (unsigned char)(g * 255), (unsigned char)(b * 255)};
}
