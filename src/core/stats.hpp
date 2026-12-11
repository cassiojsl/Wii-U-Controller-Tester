#pragma once
#include <cstddef>
#include <cstdint>
#include <deque>
#include <vector>
#include "core/snapshot.hpp"

struct MinMax {
    float min = 0, max = 0;
    void add(float v);
    void reset();
    bool empty() const { return empty_; }
private:
    bool empty_ = true;
};

class RingBuffer {
public:
    explicit RingBuffer(size_t cap = 120) : buf_(cap ? cap : 1, 0.f) {}
    void push(float v);
    size_t size() const { return size_; }
    float at(size_t i) const;  // 0 = oldest
    void clear() { size_ = 0; head_ = 0; }
private:
    std::vector<float> buf_;
    size_t size_ = 0, head_ = 0;  // head_ = next write index
};

class RateCounter {
public:
    void tick(double nowSeconds, int samples = 1);
    double hz() const { return hz(last_); }          // rate as of the last tick
    double hz(double nowSeconds) const;               // rate over the last 1 s ending at nowSeconds
    uint64_t total() const { return total_; }
    void reset();
private:
    std::deque<double> times_;
    double last_ = 0;
    uint64_t total_ = 0;
};

struct StickStats {
    MinMax x, y;
    Vec2 last;
    uint64_t samples = 0;
    void add(Vec2 v);
    void reset();
    float maxRadius() const { return maxR_; }
    Vec2 restEstimate() const;  // mean of samples with |v| < 0.15 (center offset / drift)

    // Gate: how far the stick reaches in each direction, for tracing its outline.
    static constexpr int kGateBins = 32;
    static int gateBin(Vec2 v);  // direction -> bin; bin 0 points right, counterclockwise
    float gateRadius(int bin) const { return gate_[bin]; }
    int gateFilled() const;       // bins reached near the edge
    float gateRoundness() const;  // shortest / longest direction; -1 until all bins are reached
private:
    float maxR_ = 0;
    float gate_[kGateBins] = {};
    double restX_ = 0, restY_ = 0;
    uint64_t restN_ = 0;
};

// An analog trigger: how far it was pulled, and where its click fires. The click is the
// digital button at the end of the travel; a trigger that clicks early or late is worn.
struct TriggerStats {
    float max = 0;        // furthest pull seen (0..1)
    float clickAt = -1;   // pull when the click last fired, -1 = not yet
    uint32_t clicks = 0;
    void add(float pull, bool click);
    void reset() { *this = TriggerStats(); }
private:
    bool clicked_ = false;
};

const char* batteryLabel(int level, int max);
