#include "core/stats.hpp"
#include <cmath>
#include "core/i18n.hpp"

void MinMax::add(float v) {
    if (!std::isfinite(v)) return;
    if (empty_) { min = max = v; empty_ = false; return; }
    if (v < min) min = v;
    if (v > max) max = v;
}
void MinMax::reset() { min = max = 0; empty_ = true; }

void RingBuffer::push(float v) {
    buf_[head_] = v;
    head_ = (head_ + 1) % buf_.size();
    if (size_ < buf_.size()) ++size_;
}
float RingBuffer::at(size_t i) const {
    if (i >= size_) return 0.f;
    size_t oldest = (head_ + buf_.size() - size_) % buf_.size();
    return buf_[(oldest + i) % buf_.size()];
}

void RateCounter::tick(double now, int samples) {
    for (int i = 0; i < samples; ++i) times_.push_back(now);
    last_ = now;
    total_ += samples;
    while (!times_.empty() && now - times_.front() > 1.0) times_.pop_front();
}
double RateCounter::hz(double now) const {
    size_t n = 0;
    for (double t : times_) if (now - t <= 1.0 && now - t >= 0.0) ++n;
    // n ticks inside a 1 s window ending at `now` == events per second
    return (double)n;
}
void RateCounter::reset() { times_.clear(); last_ = 0; total_ = 0; }

// Only pushes this far from the center count toward the gate outline.
constexpr float kGateEdge = 0.5f;

void StickStats::add(Vec2 v) {
    if (!std::isfinite(v.x) || !std::isfinite(v.y)) return;
    last = v;
    ++samples;
    x.add(v.x); y.add(v.y);
    float r = std::sqrt(v.x * v.x + v.y * v.y);
    if (r > maxR_) maxR_ = r;
    if (r < 0.15f) { restX_ += v.x; restY_ += v.y; ++restN_; }
    if (r >= kGateEdge) {
        float& g = gate_[gateBin(v)];
        if (r > g) g = r;
    }
}

int StickStats::gateBin(Vec2 v) {
    constexpr float kTwoPi = 6.2831853f;
    float a = std::atan2(v.y, v.x);
    if (a < 0) a += kTwoPi;
    const int bin = (int)std::floor(a / kTwoPi * kGateBins + 0.5f);  // bins centered on their direction
    return bin % kGateBins;
}

int StickStats::gateFilled() const {
    int n = 0;
    for (float r : gate_) if (r > 0) ++n;
    return n;
}

float StickStats::gateRoundness() const {
    if (gateFilled() < kGateBins) return -1;
    float lo = gate_[0], hi = gate_[0];
    for (float r : gate_) { lo = std::min(lo, r); hi = std::max(hi, r); }
    return lo / hi;
}
void StickStats::reset() { *this = StickStats(); }
Vec2 StickStats::restEstimate() const {
    if (!restN_) return {0, 0};
    return {(float)(restX_ / restN_), (float)(restY_ / restN_)};
}

const char* batteryLabel(int level, int max) {
    if (level < 0 || level > max || max <= 0) return tr(S_BatUnknown);
    switch ((level * 4 + max / 2) / max) {  // on the 0..4 scale of the labels
        case 4: return tr(S_BatFull);
        case 3: return tr(S_BatGood);
        case 2: return tr(S_BatMedium);
        case 1: return tr(S_BatLow);
        case 0: return tr(S_BatCritical);
        default: return tr(S_BatUnknown);
    }
}

void TriggerStats::add(float pull, bool click) {
    if (pull > max) max = pull;
    if (click && !clicked_) {  // the click just fired
        clickAt = pull;
        ++clicks;
    }
    clicked_ = click;
}
