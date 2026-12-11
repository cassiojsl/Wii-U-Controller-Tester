#pragma once
#include <bitset>

// Which parts of the touch screen were touched. Gaps show dead areas.
class TouchCoverage {
public:
    static constexpr int kCols = 64, kRows = 36;
    void mark(float x, float y);           // x, y in 0..1; others ignored
    void stroke(float x0, float y0, float x1, float y1);  // every cell on the line between two samples
    bool covered(int col, int row) const { return cells_[row * kCols + col]; }
    int count() const { return (int)cells_.count(); }
    double percent() const { return 100.0 * count() / (kCols * kRows); }
    void clear() { cells_.reset(); }
private:
    std::bitset<kCols * kRows> cells_;
};

// Turns raw touch into taps: a tap is a release close to where the finger landed.
// Dragging (like the touch test) never taps.
class TapTracker {
public:
    static constexpr float kMaxMove = 24;  // pixels
    bool update(bool touching, float x, float y);  // true on the frame of a tap
    float x = 0, y = 0;                            // where the tap started
private:
    bool down_ = false, moved_ = false;
};
