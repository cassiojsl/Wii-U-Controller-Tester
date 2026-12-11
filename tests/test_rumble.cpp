#include "check.hpp"
#include "core/rumble.hpp"

TEST(short_rumble_is_a_quick_tap) {
    CHECK(rumbleMotorOn(RumblePattern::Short, 0.0));
    CHECK(rumbleMotorOn(RumblePattern::Short, 0.25));
    CHECK(!rumbleMotorOn(RumblePattern::Short, 0.35));
    CHECK(rumbleLength(RumblePattern::Short) < 0.5);
}

TEST(long_rumble_stays_on_for_three_seconds) {
    CHECK(rumbleMotorOn(RumblePattern::Long, 2.9));
    CHECK(!rumbleMotorOn(RumblePattern::Long, 3.1));
    CHECK(rumbleLength(RumblePattern::Long) == 3.0);
}

TEST(pulse_rumble_switches_on_and_off) {
    CHECK(rumbleMotorOn(RumblePattern::Pulse, 0.05));   // on
    CHECK(!rumbleMotorOn(RumblePattern::Pulse, 0.2));   // off
    CHECK(rumbleMotorOn(RumblePattern::Pulse, 0.35));   // on again
    CHECK(!rumbleMotorOn(RumblePattern::Pulse, 3.1));   // over
}
