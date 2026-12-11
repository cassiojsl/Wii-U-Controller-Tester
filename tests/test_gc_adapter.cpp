#include "check.hpp"
#include "core/gc_adapter.hpp"

namespace {
// An input report with one controller in `port` and every other port empty.
struct Report {
    uint8_t b[kGcReportSize] = {kGcReportId};
    uint8_t* port(int p) { return b + 1 + 9 * p; }
};
}  // namespace

TEST(empty_port_reads_as_disconnected) {
    Report r;
    Snapshot s;
    CHECK(parseGcReport(r.b, kGcReportSize, 0, s));
    CHECK(!s.connected);
}

TEST(wired_controller_buttons_map_to_unified_bits) {
    Report r;
    uint8_t* p = r.port(2);
    p[0] = 0x10;         // wired controller
    p[1] = 0x01 | 0x80;  // A, Up
    p[2] = 0x01 | 0x02;  // Start, Z
    p[3] = p[4] = p[5] = p[6] = 128;
    Snapshot s;
    CHECK(parseGcReport(r.b, kGcReportSize, 2, s));
    CHECK(s.connected);
    CHECK(s.kind == DeviceKind::GameCube);
    CHECK(s.buttons == (BtnA | BtnUp | BtnPlus | BtnZ));
}

TEST(wavebird_counts_as_connected) {
    Report r;
    r.port(1)[0] = 0x20;
    Snapshot s;
    parseGcReport(r.b, kGcReportSize, 1, s);
    CHECK(s.connected);
}

TEST(sticks_center_at_128_and_point_up_for_high_values) {
    Report r;
    uint8_t* p = r.port(0);
    p[0] = 0x10;
    p[3] = 228; p[4] = 128;  // main stick full right
    p[5] = 128; p[6] = 28;   // C-stick full down
    Snapshot s;
    parseGcReport(r.b, kGcReportSize, 0, s);
    CHECK_NEAR(s.stickL.x, 1, 1e-6); CHECK_NEAR(s.stickL.y, 0, 1e-6);
    CHECK_NEAR(s.stickR.x, 0, 1e-6); CHECK_NEAR(s.stickR.y, -1, 1e-6);
}

TEST(analog_triggers_read_0_to_1_and_the_click_is_a_button) {
    Report r;
    uint8_t* p = r.port(0);
    p[0] = 0x10;
    p[2] = 0x08;  // L clicked
    p[7] = 255; p[8] = 51;
    Snapshot s;
    parseGcReport(r.b, kGcReportSize, 0, s);
    CHECK_NEAR(s.triggerL, 1, 1e-6);
    CHECK_NEAR(s.triggerR, 0.2, 1e-6);
    CHECK(s.buttons & BtnL);
    CHECK(!(s.buttons & BtnR));
}

TEST(bad_report_is_rejected) {
    Report r;
    Snapshot s;
    CHECK(!parseGcReport(r.b, 10, 0, s));  // too short
    r.b[0] = 0x00;
    CHECK(!parseGcReport(r.b, kGcReportSize, 0, s));  // not an input report
}

TEST(rumble_command_lists_every_port) {
    uint8_t cmd[5];
    gcRumbleCommand(cmd, 0b0101);
    CHECK(cmd[0] == 0x11);
    CHECK(cmd[1] == 1 && cmd[2] == 0 && cmd[3] == 1 && cmd[4] == 0);
}
