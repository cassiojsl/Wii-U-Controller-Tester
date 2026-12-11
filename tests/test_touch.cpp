#include "check.hpp"
#include "core/touch.hpp"

TEST(touch_coverage_marks_each_cell_once) {
    TouchCoverage c;
    c.mark(0.f, 0.f);
    c.mark(0.999f, 0.999f);
    c.mark(0.f, 0.f);
    CHECK(c.count() == 2);
    CHECK(c.covered(0, 0));
    CHECK(c.covered(TouchCoverage::kCols - 1, TouchCoverage::kRows - 1));
    CHECK(!c.covered(1, 0));
}
TEST(touch_coverage_ignores_out_of_range_and_clears) {
    TouchCoverage c;
    c.mark(1.5f, 0.5f);
    c.mark(-0.1f, 0.5f);
    CHECK(c.count() == 0);
    c.mark(0.5f, 0.5f);
    CHECK_NEAR(c.percent(), 100.0 / (TouchCoverage::kCols * TouchCoverage::kRows), 1e-6);
    c.clear();
    CHECK(c.count() == 0);
}
TEST(tap_fires_on_release_at_start_point) {
    TapTracker t;
    CHECK(!t.update(true, 100, 100));
    CHECK(!t.update(true, 104, 102));   // small wobble is fine
    CHECK(t.update(false, 0, 0));
    CHECK_NEAR(t.x, 100, 1e-6); CHECK_NEAR(t.y, 100, 1e-6);
    CHECK(!t.update(false, 0, 0));      // only once
}
TEST(tap_cancelled_when_finger_drags) {
    TapTracker t;
    t.update(true, 100, 100);
    t.update(true, 200, 100);
    CHECK(!t.update(false, 0, 0));
}

TEST(stroke_fills_every_cell_between_two_points) {
    TouchCoverage c;
    c.stroke(0.05f, 0.5f, 0.95f, 0.5f);  // fast swipe across the screen
    const int row = (int)(0.5f * TouchCoverage::kRows);
    for (int col = (int)(0.05f * TouchCoverage::kCols); col <= (int)(0.95f * TouchCoverage::kCols); ++col)
        CHECK(c.covered(col, row));
}

TEST(right_and_bottom_edges_count) {
    TouchCoverage c;
    c.mark(1.f, 1.f);  // the very corner reads as 1.0
    CHECK(c.covered(TouchCoverage::kCols - 1, TouchCoverage::kRows - 1));
}
