#include <cstring>
#include <vpad/input.h>
#include <SDL2/SDL.h>
#include "core/normalize.hpp"
#include "platform/input.hpp"
#include "platform/input_internal.hpp"

namespace input {
namespace {
bool g_rumble = false;
uint32_t g_nextPulse = 0;
uint8_t g_pattern[120];
}

void vpadInit() {
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
    VPADInit();
#pragma GCC diagnostic pop
    std::memset(g_pattern, 0xFF, sizeof(g_pattern));
}

void vpadPoll(Snapshot& s) {
    // Read every queued sample (newest first) so quick presses are not lost.
    static VPADStatus buf[16];
    VPADReadError err = VPAD_READ_SUCCESS;
    int32_t n = VPADRead(VPAD_CHAN_0, buf, 16, &err);
    const VPADStatus& st = buf[0];
    s.kind = DeviceKind::GamePad;
    s.hasGyro = s.hasAccel = s.hasTouch = true;
    s.hasPointer = false;
    if (err == VPAD_READ_INVALID_CONTROLLER) {
        s = Snapshot();
        s.kind = DeviceKind::GamePad;
        return;
    }
    s.connected = true;
    s.pressedSince = 0;
    if (err != VPAD_READ_SUCCESS || n <= 0) return;  // keep previous sample

    s.sampleSeq += n;
    uint32_t edges = 0;
    for (int i = 0; i < n; ++i) edges |= buf[i].trigger;
    s.pressedSince = mapVpadButtons(edges);
    s.rawButtons = st.hold;
    s.buttons = mapVpadButtons(st.hold);
    s.stickL = clampStick(st.leftStick.x, st.leftStick.y);
    s.stickR = clampStick(st.rightStick.x, st.rightStick.y);
    s.triggerL = s.triggerR = 0;
    // VPAD gyro: 1.0 = 360 degrees per second (documented in wut); convert to degrees/s.
    s.gyro = finiteOr0(Vec3{st.gyro.x * 360.f, st.gyro.y * 360.f, st.gyro.z * 360.f});
    s.accel = finiteOr0(Vec3{st.accelerometer.acc.x, st.accelerometer.acc.y, st.accelerometer.acc.z});
    // Orientation the system tracks from the gyro: the GamePad's x, y and z axes.
    auto vec = [](const VPADVec3D& v) { return finiteOr0(Vec3{v.x, v.y, v.z}); };
    s.orient = Mat3{vec(st.direction.x), vec(st.direction.y), vec(st.direction.z)};
    s.hasOrient = true;
    s.battery = batteryFromVpad(st.battery);
    s.batteryMax = 5;
    s.charging = vpadCharging(st.battery);
    s.volume = st.slideVolume;
    s.headphones = st.usingHeadphones ? 1 : 0;
    s.mag = vec(st.mag);
    s.hasMag = true;

    VPADTouchData cal;
    VPADGetTPCalibratedPoint(VPAD_CHAN_0, &cal, &buf[0].tpNormal);
    s.touch[0] = TouchPoint();
    s.touch[1] = TouchPoint();
    if (cal.touched && cal.validity == 0) {
        s.touch[0] = {cal.x / 1280.f, cal.y / 720.f, 1.f, true};
    }
}

void vpadRumble(bool on) {
    g_rumble = on;
    if (on) {
        VPADControlMotor(VPAD_CHAN_0, g_pattern, sizeof(g_pattern));
        g_nextPulse = SDL_GetTicks() + 1500;
    } else {
        VPADStopMotor(VPAD_CHAN_0);
    }
}

void vpadTick() {
    if (g_rumble && SDL_GetTicks() >= g_nextPulse) vpadRumble(true);
}

void vpadSensorBar(bool on) {
    static int last = -1;  // only tell the GamePad when it changes
    if ((int)on == last) return;
    last = on;
    VPADSetSensorBar(VPAD_CHAN_0, on ? TRUE : FALSE);
}

void vpadShutdown() {
    VPADStopMotor(VPAD_CHAN_0);
    VPADSetSensorBar(VPAD_CHAN_0, FALSE);
}
}  // namespace input
