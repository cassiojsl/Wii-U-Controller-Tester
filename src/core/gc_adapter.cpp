#include "core/gc_adapter.hpp"

namespace {
// Stick axis 0..255 with the center at 128; about 100 steps reach the edge.
float axis(uint8_t v) {
    const float f = (v - 128) / 100.f;
    return f < -1 ? -1 : (f > 1 ? 1 : f);
}
}  // namespace

bool parseGcReport(const uint8_t* r, int len, int port, Snapshot& s) {
    if (len < kGcReportSize || r[0] != kGcReportId || port < 0 || port >= kGcPorts) return false;
    const uint8_t* p = r + 1 + 9 * port;
    const uint8_t type = p[0] >> 4;  // 1 = wired, 2 = wireless (WaveBird), 0 = empty
    s.kind = DeviceKind::GameCube;
    s.connected = type == 1 || type == 2;
    s.extensionType = p[0];
    s.rawButtons = p[1] | (p[2] << 8);
    s.battery = -1;  // the adapter doesn't report one
    if (!s.connected) {
        s.buttons = 0;
        return true;
    }
    uint32_t b = 0;
    if (p[1] & 0x01) b |= BtnA;
    if (p[1] & 0x02) b |= BtnB;
    if (p[1] & 0x04) b |= BtnX;
    if (p[1] & 0x08) b |= BtnY;
    if (p[1] & 0x10) b |= BtnLeft;
    if (p[1] & 0x20) b |= BtnRight;
    if (p[1] & 0x40) b |= BtnDown;
    if (p[1] & 0x80) b |= BtnUp;
    if (p[2] & 0x01) b |= BtnPlus;  // Start
    if (p[2] & 0x02) b |= BtnZ;
    if (p[2] & 0x04) b |= BtnR;     // trigger pressed all the way (click)
    if (p[2] & 0x08) b |= BtnL;
    s.buttons = b;
    s.stickL = {axis(p[3]), axis(p[4])};
    s.stickR = {axis(p[5]), axis(p[6])};  // C-stick
    s.triggerL = p[7] / 255.f;
    s.triggerR = p[8] / 255.f;
    return true;
}

void gcRumbleCommand(uint8_t out[5], unsigned ports) {
    out[0] = 0x11;
    for (int i = 0; i < kGcPorts; ++i) out[1 + i] = (ports >> i) & 1;
}
