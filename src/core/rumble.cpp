#include "core/rumble.hpp"
#include <cmath>

double rumbleLength(RumblePattern p) {
    switch (p) {
    case RumblePattern::Short: return 0.3;
    case RumblePattern::Long:  return 3.0;
    case RumblePattern::Pulse: return 3.0;
    }
    return 0.0;
}

bool rumbleMotorOn(RumblePattern p, double t) {
    if (t < 0 || t >= rumbleLength(p)) return false;
    if (p != RumblePattern::Pulse) return true;
    return std::fmod(t, 0.3) < 0.15;  // 0.15 s on, 0.15 s off
}
