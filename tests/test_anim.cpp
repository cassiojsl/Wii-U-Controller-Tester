#include "check.hpp"
#include "core/anim.hpp"

TEST(ease_out_starts_fast_and_ends_at_one) {
    CHECK_NEAR(easeOut(0.f), 0.0, 1e-6);
    CHECK_NEAR(easeOut(1.f), 1.0, 1e-6);
    CHECK(easeOut(0.5f) > 0.75f);           // most of the move happens early
    CHECK_NEAR(easeOut(-1.f), 0.0, 1e-6);   // clamped
    CHECK_NEAR(easeOut(2.f), 1.0, 1e-6);
}
TEST(tween_runs_for_its_duration) {
    Tween t(0.2);
    CHECK(!t.running(0.0));
    CHECK_NEAR(t.progress(0.0), 1.0, 1e-6);  // never started = finished
    t.start(10.0);
    CHECK(t.running(10.1));
    CHECK_NEAR(t.progress(10.1), 0.5, 1e-6);
    CHECK(!t.running(10.25));
    CHECK_NEAR(t.progress(10.25), 1.0, 1e-6);
}
TEST(snap_rounds_to_the_pixel_grid) {
    CHECK_NEAR(snapTo(7.4f, 3.f), 6.0, 1e-6);
    CHECK_NEAR(snapTo(7.6f, 3.f), 9.0, 1e-6);
    CHECK_NEAR(snapTo(-4.f, 3.f), -3.0, 1e-6);
}
TEST(lerp_mixes_two_values) {
    CHECK_NEAR(lerp(10.f, 20.f, 0.25f), 12.5, 1e-6);
}
