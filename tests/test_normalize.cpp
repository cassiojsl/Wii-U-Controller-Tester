#include "check.hpp"
#include "core/normalize.hpp"
#include <limits>

TEST(vpad_buttons_map_each_bit) {
    struct { uint32_t raw, want; } t[] = {
        {0x8000, BtnA}, {0x4000, BtnB}, {0x2000, BtnX}, {0x1000, BtnY},
        {0x0800, BtnLeft}, {0x0400, BtnRight}, {0x0200, BtnUp}, {0x0100, BtnDown},
        {0x0080, BtnZL}, {0x0040, BtnZR}, {0x0020, BtnL}, {0x0010, BtnR},
        {0x0008, BtnPlus}, {0x0004, BtnMinus}, {0x0002, BtnHome},
        {0x00020000, BtnStickR}, {0x00040000, BtnStickL}, {0x00010000, BtnTv},
    };
    for (auto& c : t) CHECK(mapVpadButtons(c.raw) == c.want);
    CHECK(mapVpadButtons(0) == 0);
    CHECK(mapVpadButtons(0x0001) == 0);          // SYNC is not tested
    CHECK(mapVpadButtons(0x80000000u) == 0);     // REPEAT flag ignored
    CHECK(mapVpadButtons(0x8000 | 0x0002) == (BtnA | BtnHome));
}
TEST(kpad_core_plus_minus_home_distinct) {
    CHECK(mapKpadCore(0x0010) == BtnPlus); CHECK(mapKpadCore(0x1000) == BtnMinus); CHECK(mapKpadCore(0x8000) == BtnHome);
    CHECK(mapKpadCore(0x0800) == BtnA); CHECK(mapKpadCore(0x0400) == BtnB);
    CHECK(mapKpadCore(0x0200) == BtnOne); CHECK(mapKpadCore(0x0100) == BtnTwo);
    CHECK(mapKpadCore(0x0001) == BtnLeft); CHECK(mapKpadCore(0x0002) == BtnRight);
    CHECK(mapKpadCore(0x0004) == BtnDown); CHECK(mapKpadCore(0x0008) == BtnUp);
}
TEST(nunchuk_c_z_from_extension_bits) {
    CHECK(mapKpadNunchuk(0, 0x4000) == BtnC); CHECK(mapKpadNunchuk(0, 0x2000) == BtnZ);
    CHECK(mapKpadNunchuk(0x0800, 0x4000 | 0x2000) == (BtnA | BtnC | BtnZ));
    CHECK(mapKpadNunchuk(0x4000, 0) == 0);   // C/Z bits in the core mask must not leak
}
TEST(classic_triggers_and_sticks_buttons) {
    CHECK(mapKpadClassic(0x00000004) == BtnZR); CHECK(mapKpadClassic(0x00000080) == BtnZL);
    CHECK(mapKpadClassic(0x00000200) == BtnR);  CHECK(mapKpadClassic(0x00002000) == BtnL);
    CHECK(mapKpadClassic(0x00000010) == BtnA);  CHECK(mapKpadClassic(0x00000040) == BtnB);
    CHECK(mapKpadClassic(0x00000008) == BtnX);  CHECK(mapKpadClassic(0x00000020) == BtnY);
    CHECK(mapKpadClassic(0x00000400) == BtnPlus); CHECK(mapKpadClassic(0x00001000) == BtnMinus);
    CHECK(mapKpadClassic(0x00000800) == BtnHome);
    CHECK(mapKpadClassic(0x00000001) == BtnUp); CHECK(mapKpadClassic(0x00004000) == BtnDown);
    CHECK(mapKpadClassic(0x00000002) == BtnLeft); CHECK(mapKpadClassic(0x00008000) == BtnRight);
    CHECK(mapKpadClassic(0x00010000) == 0);  // stick emulation bits are not buttons
}
TEST(pro_stick_click_buttons) {
    CHECK(mapKpadPro(0x00010000) == BtnStickR); CHECK(mapKpadPro(0x00020000) == BtnStickL);
    CHECK(mapKpadPro(0x00000004) == BtnZR); CHECK(mapKpadPro(0x00000080) == BtnZL);
    CHECK(mapKpadPro(0x00000200) == BtnR);  CHECK(mapKpadPro(0x00002000) == BtnL);
    CHECK(mapKpadPro(0x00000010) == BtnA);  CHECK(mapKpadPro(0x00000040) == BtnB);
    CHECK(mapKpadPro(0x00000100) == 0);     // reserved bit
    CHECK(mapKpadPro(0x00200000) == 0);     // emulation bit
}
TEST(kind_from_extension_table) {
    CHECK(kindFromExtension(0x00, false) == DeviceKind::WiiRemote);
    CHECK(kindFromExtension(0x00, true) == DeviceKind::WiiRemotePlus);
    CHECK(kindFromExtension(0x05, true) == DeviceKind::WiiRemotePlus);
    CHECK(kindFromExtension(0x05, false) == DeviceKind::WiiRemotePlus);
    CHECK(kindFromExtension(0x01, false) == DeviceKind::WiiRemoteNunchuk);
    CHECK(kindFromExtension(0x06, true) == DeviceKind::WiiRemoteNunchuk);
    CHECK(kindFromExtension(0x02, false) == DeviceKind::WiiRemoteClassic);
    CHECK(kindFromExtension(0x07, true) == DeviceKind::WiiRemoteClassic);
    CHECK(kindFromExtension(0x1f, false) == DeviceKind::ProController);
    CHECK(kindFromExtension(0x03, false) == DeviceKind::Unknown);   // balance board
    CHECK(kindFromExtension(0xfd, false) == DeviceKind::Unknown);   // device not found
    CHECK(kindFromExtension(0xff, false) == DeviceKind::Unknown);
}
TEST(clamp_stick_handles_nan_and_range) {
    Vec2 a = clampStick(2.f, -3.f); CHECK_NEAR(a.x, 1, 1e-6); CHECK_NEAR(a.y, -1, 1e-6);
    Vec2 b = clampStick(std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity());
    CHECK_NEAR(b.x, 0, 1e-6); CHECK_NEAR(b.y, 0, 1e-6);
    Vec2 c = clampStick(0.25f, -0.5f); CHECK_NEAR(c.x, 0.25, 1e-6); CHECK_NEAR(c.y, -0.5, 1e-6);
}
TEST(battery_mapping) {
    CHECK(batteryFromWpad(0) == 0); CHECK(batteryFromWpad(4) == 4); CHECK(batteryFromWpad(200) == -1);
    // The GamePad reports 0..5 as is; 6 means charging, with no level.
    CHECK(batteryFromVpad(0) == 0); CHECK(batteryFromVpad(3) == 3); CHECK(batteryFromVpad(5) == 5);
    CHECK(batteryFromVpad(6) == -1); CHECK(batteryFromVpad(99) == -1);
    CHECK(vpadCharging(6)); CHECK(!vpadCharging(5));
}

TEST(probe_only_no_controller_means_disconnected) {
    CHECK(probeMeansDisconnected(-1));   // WPAD_ERROR_NO_CONTROLLER
    CHECK(!probeMeansDisconnected(0));   // WPAD_ERROR_NONE
    CHECK(!probeMeansDisconnected(-2));  // WPAD_ERROR_NOT_READY: still connected
}

TEST(finite_or_zero_drops_nan_and_inf) {
    CHECK(finiteOr0(std::numeric_limits<float>::quiet_NaN()) == 0.f);
    CHECK(finiteOr0(std::numeric_limits<float>::infinity()) == 0.f);
    CHECK(finiteOr0(1.5f) == 1.5f);
    Vec3 v = finiteOr0(Vec3{1.f, std::numeric_limits<float>::quiet_NaN(), -2.f});
    CHECK(v.x == 1.f); CHECK(v.y == 0.f); CHECK(v.z == -2.f);
}

TEST(motionplus_mode_follows_the_extension) {
    // Off unless the motion test needs it, so a Nunchuk or Classic plugged in later is seen.
    CHECK(motionPlusMode(0x00, false) == 0);
    CHECK(motionPlusMode(0x01, false) == 0);
    // On: the passthrough mode that keeps the extension readable.
    CHECK(motionPlusMode(0x00, true) == 4);  // MotionPlus only
    CHECK(motionPlusMode(0x05, true) == 4);
    CHECK(motionPlusMode(0x01, true) == 5);  // with Nunchuk
    CHECK(motionPlusMode(0x06, true) == 5);
    CHECK(motionPlusMode(0x02, true) == 7);  // with Classic
    CHECK(motionPlusMode(0x07, true) == 7);
    CHECK(motionPlusMode(0x1f, true) == 0);  // Pro Controller has none
}
