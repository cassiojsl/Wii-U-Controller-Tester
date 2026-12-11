#include "core/touch.hpp"
#include <algorithm>
#include <cmath>

void TouchCoverage::mark(float x, float y) {
    if (!(x >= 0.f && x <= 1.f && y >= 0.f && y <= 1.f)) return;  // also rejects NaN
    const int col = std::min((int)(x * kCols), kCols - 1), row = std::min((int)(y * kRows), kRows - 1);
    cells_.set(row * kCols + col);
}

// Samples arrive once per frame, so a quick stroke jumps over cells: fill the gap.
void TouchCoverage::stroke(float x0, float y0, float x1, float y1) {
    const float dx = (x1 - x0) * kCols, dy = (y1 - y0) * kRows;  // distance in cells
    const int steps = (int)std::ceil(std::max(std::fabs(dx), std::fabs(dy)) * 4) + 1;  // 4 per cell
    if (!(steps > 0 && steps < 100000)) return mark(x1, y1);  // NaN or absurd jump
    for (int i = 0; i <= steps; ++i) {
        const float t = (float)i / steps;
        mark(x0 + (x1 - x0) * t, y0 + (y1 - y0) * t);
    }
}

bool TapTracker::update(bool touching, float tx, float ty) {
    if (touching) {
        if (!down_) { down_ = true; moved_ = false; x = tx; y = ty; }
        else if (std::hypot(tx - x, ty - y) > kMaxMove) moved_ = true;
        return false;
    }
    const bool tap = down_ && !moved_;
    down_ = false;
    return tap;
}
