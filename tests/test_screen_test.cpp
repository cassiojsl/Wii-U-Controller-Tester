#include "check.hpp"
#include "core/screen_test.hpp"

TEST(screen_test_walks_through_every_color) {
    ScreenTest t;
    CHECK(!t.active());
    t.start();
    CHECK(t.active());
    CHECK(t.step() == 0);
    for (int i = 1; i < kScreenSteps; ++i) { t.next(); CHECK(t.step() == i); }
    t.next();                 // past the last step: done
    CHECK(!t.active());
}

TEST(screen_test_colors_start_with_white_and_end_with_rainbow) {
    CHECK(screenColor(0, 0).r == 255 && screenColor(0, 0).g == 255 && screenColor(0, 0).b == 255);
    CHECK(screenStepIsRainbow(kScreenSteps - 1));
    CHECK(!screenStepIsRainbow(0));
    // The rainbow changes over time.
    const ScreenRgb a = screenColor(kScreenSteps - 1, 0.0), b = screenColor(kScreenSteps - 1, 1.0);
    CHECK(a.r != b.r || a.g != b.g || a.b != b.b);
}

TEST(screen_test_can_be_stopped) {
    ScreenTest t; t.start(); t.next(); t.stop();
    CHECK(!t.active());
}
