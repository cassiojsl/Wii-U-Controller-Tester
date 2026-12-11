#include "check.hpp"
#include "core/registry.hpp"
#include <cmath>
#include "core/orient.hpp"

static Snapshot dev(DeviceKind k, bool connected = true, uint32_t seq = 1) {
    Snapshot s; s.kind = k; s.connected = connected; s.sampleSeq = seq; return s;
}
static void feed(Registry& r, Snapshot (&in)[kRegistryDevices], double now) { r.update(in, kRegistryDevices, now); }

TEST(select_only_connected_devices) {
    Registry r; Snapshot in[kRegistryDevices];
    in[0] = dev(DeviceKind::GamePad); in[2] = dev(DeviceKind::WiiRemote);
    feed(r, in, 0);
    CHECK(r.count() == 2);
    r.select(2); CHECK(r.selectedIndex() == 2);
    r.select(3); CHECK(r.selectedIndex() == 2);   // not connected: ignored
    r.select(0); CHECK(r.selectedIndex() == 0);
}
TEST(selection_stays_on_disconnected_device) {
    Registry r; Snapshot in[kRegistryDevices];
    in[0] = dev(DeviceKind::GamePad); in[2] = dev(DeviceKind::WiiRemote);
    feed(r, in, 0); r.select(2); CHECK(r.selectedIndex() == 2);
    in[2].connected = false; feed(r, in, 0.1);
    CHECK(r.selectedIndex() == 2);           // the screen shows "Disconnected"
    in[0].buttons = BtnA; in[0].sampleSeq = 2; feed(r, in, 0.2);
    CHECK(r.selectedIndex() == 0);           // another controller takes over on use
}
TEST(selection_with_nothing_connected_is_gamepad_slot) {
    Registry r; Snapshot in[kRegistryDevices]; feed(r, in, 0);
    CHECK(r.count() == 0); CHECK(r.selectedIndex() == 0);
    r.select(2); CHECK(r.selectedIndex() == 0);
}
TEST(reconnect_keeps_history_but_marks_connected) {
    Registry r; Snapshot in[kRegistryDevices];
    in[1] = dev(DeviceKind::ProController); in[1].buttons = BtnA; in[1].stickL = {0.5f, 0.f};
    feed(r, in, 0);
    in[1].connected = false; feed(r, in, 1);
    CHECK(!r.device(1).snap.connected); CHECK(r.device(1).pressCount[0] == 1);
    in[1] = dev(DeviceKind::ProController, true, 2); feed(r, in, 2);
    CHECK(r.device(1).snap.connected); CHECK(r.device(1).pressCount[0] == 1);
    CHECK_NEAR(r.device(1).stickL.x.max, 0.5, 1e-6);
}
TEST(press_counts_increment_on_edge_only) {
    Registry r; Snapshot in[kRegistryDevices];
    in[0] = dev(DeviceKind::GamePad); in[0].buttons = BtnA;
    for (int i = 0; i < 5; ++i) { in[0].sampleSeq = i + 1; feed(r, in, i * 0.016); }
    CHECK(r.device(0).pressCount[0] == 1);
    in[0].buttons = 0; in[0].sampleSeq = 10; feed(r, in, 1);
    in[0].buttons = BtnA; in[0].sampleSeq = 11; feed(r, in, 1.1);
    CHECK(r.device(0).pressCount[0] == 2); CHECK((r.device(0).pressedEver & BtnA) != 0);
}
TEST(reset_stats_clears_minmax_and_counts) {
    Registry r; Snapshot in[kRegistryDevices];
    in[0] = dev(DeviceKind::GamePad); in[0].buttons = BtnB; in[0].stickR = {1.f, 0.f}; feed(r, in, 0);
    r.resetStats(0);
    CHECK(r.device(0).pressCount[1] == 0); CHECK(r.device(0).pressedEver == 0);
    CHECK(r.device(0).stickR.x.empty()); CHECK(r.device(0).rate.total() == 0);
}
TEST(kind_change_updates_state) {
    Registry r; Snapshot in[kRegistryDevices];
    in[1] = dev(DeviceKind::WiiRemote); in[1].stickL = {0.9f, 0.f}; feed(r, in, 0);
    in[1] = dev(DeviceKind::WiiRemoteNunchuk, true, 2); in[1].stickL = {0.1f, 0.f}; feed(r, in, 0.1);
    CHECK(r.device(1).snap.kind == DeviceKind::WiiRemoteNunchuk);
    CHECK_NEAR(r.device(1).stickL.x.max, 0.1, 1e-6);  // stats restarted for the new extension
}
TEST(rate_ticks_only_on_new_samples) {
    Registry r; Snapshot in[kRegistryDevices]; in[0] = dev(DeviceKind::GamePad, true, 1);
    for (int i = 0; i < 120; ++i) { if (i % 2 == 0) in[0].sampleSeq++; feed(r, in, i / 120.0); }
    CHECK(r.device(0).rate.total() == 60);
}
TEST(rumble_auto_stops_after_3s) {
    Registry r; Snapshot in[kRegistryDevices]; in[0] = dev(DeviceKind::GamePad); feed(r, in, 0);
    r.setRumble(0, true, 0.0); CHECK(r.rumbling(0));
    in[0].sampleSeq++; feed(r, in, 2.9); CHECK(r.rumbling(0));
    in[0].sampleSeq++; feed(r, in, 3.1); CHECK(!r.rumbling(0));
}
TEST(rumble_stops_on_disconnect_and_deselect) {
    Registry r; Snapshot in[kRegistryDevices];
    in[0] = dev(DeviceKind::GamePad); in[1] = dev(DeviceKind::WiiRemote); feed(r, in, 0);
    r.setRumble(0, true, 0); r.select(1); CHECK(!r.rumbling(0));   // deselect
    r.setRumble(1, true, 0); in[1].connected = false; feed(r, in, 0.1); CHECK(!r.rumbling(1));
}
TEST(rumble_refused_on_disconnected_device) {
    Registry r; Snapshot in[kRegistryDevices]; feed(r, in, 0);
    r.setRumble(3, true, 0); CHECK(!r.rumbling(3));
}

TEST(active_device_follows_button_press) {
    Registry r; Snapshot in[kRegistryDevices];
    in[0] = dev(DeviceKind::GamePad); in[2] = dev(DeviceKind::ProController);
    feed(r, in, 0); CHECK(r.selectedIndex() == 0);
    in[2].buttons = BtnB; in[2].sampleSeq = 2; feed(r, in, 0.1);
    CHECK(r.selectedIndex() == 2);
}
TEST(active_device_follows_stick_motion) {
    Registry r; Snapshot in[kRegistryDevices];
    in[0] = dev(DeviceKind::GamePad); in[1] = dev(DeviceKind::WiiRemoteNunchuk);
    feed(r, in, 0);
    in[1].stickL = {0.2f, 0.f}; in[1].sampleSeq = 2; feed(r, in, 0.1);
    CHECK(r.selectedIndex() == 0);            // small wiggle is ignored
    in[1].stickL = {0.6f, 0.f}; in[1].sampleSeq = 3; feed(r, in, 0.2);
    CHECK(r.selectedIndex() == 1);
}
TEST(active_device_follows_trigger) {
    Registry r; Snapshot in[kRegistryDevices];
    in[0] = dev(DeviceKind::GamePad); in[3] = dev(DeviceKind::WiiRemoteClassic);
    feed(r, in, 0);
    in[3].triggerL = 0.8f; in[3].sampleSeq = 2; feed(r, in, 0.1);
    CHECK(r.selectedIndex() == 3);
}
TEST(motion_does_not_steal_selection) {
    Registry r; Snapshot in[kRegistryDevices];
    in[0] = dev(DeviceKind::GamePad); in[1] = dev(DeviceKind::WiiRemote);
    feed(r, in, 0);
    in[1].hasGyro = true; in[1].gyro = {300, 0, 0}; in[1].hasAccel = true; in[1].accel = {2, 0, 0};
    in[1].sampleSeq = 2; feed(r, in, 0.1);
    CHECK(r.selectedIndex() == 0);
}
TEST(held_button_does_not_keep_switching) {
    Registry r; Snapshot in[kRegistryDevices];
    in[0] = dev(DeviceKind::GamePad); in[1] = dev(DeviceKind::ProController);
    in[1].buttons = BtnA; feed(r, in, 0);           // A already held at connect
    in[0].buttons = BtnX; in[0].sampleSeq = 2; in[1].sampleSeq = 2; feed(r, in, 0.1);
    CHECK(r.selectedIndex() == 0);
    in[1].sampleSeq = 3; in[0].sampleSeq = 3; feed(r, in, 0.2);
    CHECK(r.selectedIndex() == 0);                 // still held, no new press
}

TEST(connected_at_set_on_connect) {
    Registry r; Snapshot in[kRegistryDevices];
    in[1] = dev(DeviceKind::WiiRemote); feed(r, in, 5.0);
    in[1].sampleSeq = 2; feed(r, in, 6.0);
    CHECK_NEAR(r.device(1).connectedAt, 5.0, 1e-9);
    in[1].connected = false; feed(r, in, 7.0);
    in[1] = dev(DeviceKind::WiiRemote, true, 9); feed(r, in, 8.0);
    CHECK_NEAR(r.device(1).connectedAt, 8.0, 1e-9);
}

TEST(hardware_press_edge_counts_quick_tap) {
    Registry r; Snapshot in[kRegistryDevices];
    in[0] = dev(DeviceKind::GamePad); in[1] = dev(DeviceKind::WiiRemote);
    feed(r, in, 0);
    in[1].pressedSince = BtnA; in[1].sampleSeq = 2;   // pressed and released between two frames
    feed(r, in, 0.016);
    CHECK(r.device(1).pressCount[0] == 1);
    CHECK(r.device(1).pressedEver & BtnA);
    CHECK(r.selectedIndex() == 1);
}
TEST(rate_counts_every_sample_in_a_batch) {
    Registry r; Snapshot in[kRegistryDevices];
    in[0] = dev(DeviceKind::GamePad, true, 1); feed(r, in, 0);
    in[0].sampleSeq = 5; feed(r, in, 0.016);
    CHECK(r.device(0).rate.total() == 5);
}
TEST(reconnect_does_not_inflate_sample_count) {
    Registry r; Snapshot in[kRegistryDevices];
    in[1] = dev(DeviceKind::WiiRemote, true, 500); feed(r, in, 0);
    in[1] = dev(DeviceKind::WiiRemote, false, 0); feed(r, in, 1);
    in[1] = dev(DeviceKind::WiiRemote, true, 1); feed(r, in, 2);
    CHECK(r.device(1).rate.total() == 2);
}
TEST(stop_all_rumble_clears_every_device) {
    Registry r; Snapshot in[kRegistryDevices];
    in[0] = dev(DeviceKind::GamePad); in[1] = dev(DeviceKind::WiiRemote); feed(r, in, 0);
    r.setRumble(0, true, 0);
    r.stopAllRumble();
    CHECK(!r.rumbling(0)); CHECK(!r.rumbling(1));
}
TEST(touch_coverage_follows_gamepad_touch_and_resets) {
    Registry r; Snapshot in[kRegistryDevices];
    in[0] = dev(DeviceKind::GamePad); in[0].hasTouch = true;
    in[0].touch[0].valid = true; in[0].touch[0].x = 0.5f; in[0].touch[0].y = 0.5f;
    feed(r, in, 0);
    CHECK(r.device(0).touchCover.count() == 1);
    r.resetStats(0);
    CHECK(r.device(0).touchCover.count() == 0);
}
TEST(stats_clear_when_a_different_kind_reconnects) {
    Registry r; Snapshot in[kRegistryDevices];
    in[1] = dev(DeviceKind::WiiRemote); in[1].buttons = BtnA; feed(r, in, 0);
    CHECK(r.device(1).pressCount[0] == 1);
    in[1] = dev(DeviceKind::WiiRemote, false, 0); feed(r, in, 1);
    in[1] = dev(DeviceKind::ProController, true, 1); feed(r, in, 2);
    CHECK(r.device(1).pressCount[0] == 0);
}
TEST(jittery_stick_near_threshold_selects_once) {
    Registry r; Snapshot in[kRegistryDevices];
    in[0] = dev(DeviceKind::GamePad); in[1] = dev(DeviceKind::ProController);
    feed(r, in, 0);
    in[1].stickL = {0.6f, 0}; in[1].sampleSeq = 2; feed(r, in, 0.1);
    CHECK(r.selectedIndex() == 1);
    r.select(0);
    in[1].stickL = {0.45f, 0}; in[1].sampleSeq = 3; feed(r, in, 0.2);   // small dip: still "in use"
    in[1].stickL = {0.6f, 0}; in[1].sampleSeq = 4; feed(r, in, 0.3);
    CHECK(r.selectedIndex() == 0);                                       // no re-trigger from jitter
    in[1].stickL = {0.1f, 0}; in[1].sampleSeq = 5; feed(r, in, 0.4);    // released
    in[1].stickL = {0.6f, 0}; in[1].sampleSeq = 6; feed(r, in, 0.5);
    CHECK(r.selectedIndex() == 1);
}

TEST(touch_coverage_joins_samples_of_one_stroke) {
    Registry r;
    Snapshot in[kRegistryDevices];
    in[0] = dev(DeviceKind::GamePad, true, 1);
    in[0].hasTouch = true;
    in[0].touch[0] = {0.1f, 0.5f, 1.f, true};
    feed(r, in, 0.0);
    in[0].sampleSeq = 2;
    in[0].touch[0] = {0.6f, 0.5f, 1.f, true};  // stylus moved far in one frame
    feed(r, in, 0.016);
    const int row = (int)(0.5f * TouchCoverage::kRows);
    CHECK(r.device(0).touchCover.covered((int)(0.35f * TouchCoverage::kCols), row));  // the middle

    // Lift, then touch elsewhere: no line back to the old point.
    in[0].sampleSeq = 3; in[0].touch[0].valid = false; feed(r, in, 0.032);
    in[0].sampleSeq = 4; in[0].touch[0] = {0.6f, 0.9f, 1.f, true}; feed(r, in, 0.048);
    CHECK(!r.device(0).touchCover.covered((int)(0.6f * TouchCoverage::kCols), (int)(0.7f * TouchCoverage::kRows)));
}

static Mat3 turnedY(float deg) {
    const float r = deg * 3.14159265f / 180, c = std::cos(r), s = std::sin(r);
    return Mat3{{c, 0, -s}, {0, 1, 0}, {s, 0, c}};
}

TEST(orientation_starts_centered_and_recenter_resets_it) {
    Registry r;
    Snapshot in[kRegistryDevices];
    in[0] = dev(DeviceKind::GamePad, true, 1);
    in[0].hasOrient = true;
    in[0].orient = turnedY(30);  // however it is held at first...
    feed(r, in, 0.0);
    CHECK(std::fabs(shownOrientation(r.device(0)).x.x - 1) < 1e-4f);  // ...shows straight

    in[0].sampleSeq = 2; in[0].orient = turnedY(60); feed(r, in, 0.1);
    CHECK(std::fabs(shownOrientation(r.device(0)).x.x - std::cos(0.5236f)) < 1e-3f);  // turned 30 degrees

    r.recenter(0);
    CHECK(std::fabs(shownOrientation(r.device(0)).x.x - 1) < 1e-4f);
}

TEST(without_orientation_the_view_tilts_with_gravity) {
    Registry r;
    Snapshot in[kRegistryDevices];
    in[2] = dev(DeviceKind::WiiRemote, true, 1);
    in[2].hasAccel = true;
    in[2].accel = {1, 0, 0};  // lying on its side
    feed(r, in, 0.0);
    const Vec3 down = apply(shownOrientation(r.device(2)), {1, 0, 0});
    CHECK(down.y < -0.99f);
}

TEST(rumble_pattern_drives_the_motor) {
    Registry r; Snapshot in[kRegistryDevices]; in[0].connected = true; in[0].kind = DeviceKind::GamePad;
    feed(r, in, 0);
    r.setRumble(0, true, 10.0, RumblePattern::Pulse);
    CHECK(r.motorOn(0, 10.05));
    CHECK(!r.motorOn(0, 10.2));
    CHECK(r.rumblePattern(0) == RumblePattern::Pulse);
    r.setRumble(0, false, 10.3);
    CHECK(!r.motorOn(0, 10.35));
}

TEST(volume_slider_range_is_tracked) {
    Registry r; Snapshot in[kRegistryDevices];
    in[0] = dev(DeviceKind::GamePad); in[0].volume = 120;
    feed(r, in, 0);
    in[0].volume = 10; in[0].sampleSeq = 2; feed(r, in, 0.1);
    in[0].volume = 200; in[0].sampleSeq = 3; feed(r, in, 0.2);
    CHECK(r.device(0).volMin == 10);
    CHECK(r.device(0).volMax == 200);
    r.resetStats(0);
    CHECK(r.device(0).volMin == -1);
}
