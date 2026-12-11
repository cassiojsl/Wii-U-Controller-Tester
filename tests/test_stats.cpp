#include "check.hpp"
#include "core/stats.hpp"
#include <cmath>
#include <limits>

TEST(minmax_tracks_extremes) {
    MinMax m; CHECK(m.empty());
    m.add(0.5f); m.add(-0.25f); m.add(0.9f);
    CHECK(!m.empty()); CHECK_NEAR(m.min, -0.25, 1e-6); CHECK_NEAR(m.max, 0.9, 1e-6);
}
TEST(minmax_ignores_nan_and_inf) {
    MinMax m; m.add(std::numeric_limits<float>::quiet_NaN()); m.add(std::numeric_limits<float>::infinity());
    CHECK(m.empty()); m.add(1.0f); CHECK_NEAR(m.min, 1.0, 1e-6); CHECK_NEAR(m.max, 1.0, 1e-6);
}
TEST(minmax_reset_empties) { MinMax m; m.add(2); m.reset(); CHECK(m.empty()); }
TEST(ring_overwrites_oldest) {
    RingBuffer r(3); for (int i = 1; i <= 5; ++i) r.push((float)i);
    CHECK(r.size() == 3); CHECK_NEAR(r.at(0), 3, 1e-6); CHECK_NEAR(r.at(2), 5, 1e-6);
}
TEST(ring_clear) { RingBuffer r(3); r.push(1); r.clear(); CHECK(r.size() == 0); }
TEST(rate_counter_reports_60hz) {
    RateCounter c; for (int i = 0; i < 120; ++i) c.tick(i / 60.0);
    CHECK(c.hz() >= 59 && c.hz() <= 61); CHECK(c.total() == 120);
}
TEST(rate_counter_zero_after_silence) {
    RateCounter c; for (int i = 0; i < 60; ++i) c.tick(i / 60.0);
    CHECK_NEAR(c.hz(5.0), 0, 1e-9);
}
TEST(stick_rest_estimate_offset) {
    StickStats s; for (int i = 0; i < 100; ++i) s.add({0.03f + 0.001f * (i % 3 - 1), -0.02f});
    s.add({0.9f, 0.9f});  // ignored for rest estimate
    Vec2 r = s.restEstimate(); CHECK_NEAR(r.x, 0.03, 0.005); CHECK_NEAR(r.y, -0.02, 0.005);
}
TEST(stick_max_radius_ignores_nan) {
    StickStats s; s.add({std::numeric_limits<float>::quiet_NaN(), 0.f}); s.add({0.6f, 0.8f});
    CHECK_NEAR(s.maxRadius(), 1.0, 1e-5); CHECK(s.samples == 1);
}
TEST(stick_reset_clears) { StickStats s; s.add({0.5f, 0.5f}); s.reset(); CHECK(s.samples == 0); CHECK(s.x.empty()); }
TEST(battery_labels) {
    CHECK_STR(batteryLabel(4, 4), "Full"); CHECK_STR(batteryLabel(3, 4), "Good"); CHECK_STR(batteryLabel(2, 4), "Medium");
    CHECK_STR(batteryLabel(1, 4), "Low"); CHECK_STR(batteryLabel(0, 4), "Critical"); CHECK_STR(batteryLabel(-1, 4), "Unknown");
    CHECK_STR(batteryLabel(9, 4), "Unknown");
    // GamePad scale: 0..5.
    CHECK_STR(batteryLabel(5, 5), "Full"); CHECK_STR(batteryLabel(4, 5), "Good"); CHECK_STR(batteryLabel(1, 5), "Low");
}

TEST(stick_gate_keeps_the_farthest_point_in_each_direction) {
    StickStats s;
    s.add({0.5f, 0});    // right, halfway
    s.add({0.98f, 0});   // right, at the edge
    s.add({0, 0.9f});    // up
    CHECK_NEAR(s.gateRadius(StickStats::gateBin({1, 0})), 0.98, 1e-4);
    CHECK_NEAR(s.gateRadius(StickStats::gateBin({0, 1})), 0.9, 1e-4);
    CHECK(s.gateRadius(StickStats::gateBin({-1, 0})) == 0);  // never pushed left
}

TEST(stick_gate_bins_cover_the_circle) {
    // Opposite directions land in different bins, and every bin is reachable.
    CHECK(StickStats::gateBin({1, 0}) != StickStats::gateBin({-1, 0}));
    bool seen[StickStats::kGateBins] = {};
    for (int i = 0; i < 360; ++i) {
        const float a = i * 3.14159265f / 180;
        seen[StickStats::gateBin({std::cos(a), std::sin(a)})] = true;
    }
    for (bool b : seen) CHECK(b);
}

TEST(stick_gate_roundness_needs_a_full_turn) {
    StickStats s;
    s.add({1, 0});
    CHECK(s.gateRoundness() < 0);  // not traced all the way round yet
    for (int i = 0; i < 360; ++i) {
        const float a = i * 3.14159265f / 180;
        const float r = (i >= 80 && i <= 100) ? 0.8f : 1.f;  // one short side, at the top
        s.add({r * std::cos(a), r * std::sin(a)});
    }
    CHECK(s.gateFilled() == StickStats::kGateBins);
    CHECK_NEAR(s.gateRoundness(), 0.8, 0.02);  // shortest / longest direction
}

TEST(stick_gate_ignores_the_middle) {
    StickStats s;
    s.add({0.2f, 0.1f});  // near the center: says nothing about the edge
    CHECK(s.gateFilled() == 0);
}

TEST(trigger_stats_record_the_pull_and_where_the_click_fires) {
    TriggerStats t;
    t.add(0.3f, false);
    t.add(0.7f, false);
    CHECK_NEAR(t.max, 0.7f, 1e-6);
    CHECK(t.clickAt < 0);
    CHECK(t.clicks == 0);
    t.add(0.96f, true);
    t.add(1.0f, true);  // still held: the same click
    CHECK_NEAR(t.clickAt, 0.96f, 1e-6);
    CHECK(t.clicks == 1);
    CHECK_NEAR(t.max, 1.f, 1e-6);
    t.add(0.2f, false);
    t.add(0.94f, true);  // a new click, a little earlier
    CHECK_NEAR(t.clickAt, 0.94f, 1e-6);
    CHECK(t.clicks == 2);
    t.reset();
    CHECK(t.clicks == 0 && t.max == 0 && t.clickAt < 0);
}
