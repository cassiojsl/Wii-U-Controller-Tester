#include <cstring>
#include <padscore/kpad.h>
#include <padscore/wpad.h>
#include <SDL2/SDL.h>
#include "core/normalize.hpp"
#include "platform/input_internal.hpp"

namespace input {
namespace {
constexpr int kChans = 4;
WPADInfo g_info[kChans];
uint32_t g_nextInfo[kChans];
int g_mplsMode[kChans];      // MotionPlus mode last asked for; -1 = not asked yet
bool g_mplsWanted[kChans];   // the motion test is open for this remote

void infoDone(WPADChan, WPADError) {}

Snapshot disconnected() { return Snapshot(); }
}  // namespace

void kpadInit() {
    KPADInit();
    WPADEnableURCC(TRUE);  // allow Wii U Pro Controllers
    for (int i = 0; i < kChans; ++i) {
        KPADEnableDPD((KPADChan)i);
        std::memset(&g_info[i], 0, sizeof(WPADInfo));
        g_info[i].batteryLevel = 0xFF;
        g_nextInfo[i] = 0;
        g_mplsMode[i] = -1;
        g_mplsWanted[i] = false;
    }
}

void kpadPoll(int chan, Snapshot& s) {
    WPADExtensionType probeExt = WPAD_EXT_UNKNOWN;
    const int32_t probe = WPADProbe((WPADChan)chan, &probeExt);
    if (probeMeansDisconnected(probe)) {
        s = disconnected();
        g_info[chan].batteryLevel = 0xFF;  // forget the old level until it is read again
        g_nextInfo[chan] = 0;
        g_mplsMode[chan] = -1;
        return;
    }
    s.pressedSince = 0;
    if (probe != WPAD_ERROR_NONE) return;  // busy (e.g. extension swap): keep the last state
    s.connected = true;

    uint32_t now = SDL_GetTicks();
    if (now >= g_nextInfo[chan]) {
        g_nextInfo[chan] = now + 2000;
        WPADGetInfoAsync((WPADChan)chan, &g_info[chan], infoDone);
    }
    s.battery = batteryFromWpad(g_info[chan].batteryLevel);

    // Read every queued sample (newest first) so quick presses are not lost.
    static KPADStatus buf[16];
    KPADError kerr = KPAD_ERROR_OK;
    uint32_t n = KPADReadEx((KPADChan)chan, buf, 16, &kerr);
    if (kerr != KPAD_ERROR_OK || n == 0) return;  // keep previous sample, still connected
    const KPADStatus& st = buf[0];

    s.sampleSeq += n;

    // MotionPlus is on only while the motion test needs it, in the mode that matches the
    // extension. Left on in "MotionPlus only" mode, it would hide a Nunchuk plugged in later.
    const int mode = motionPlusMode(st.extensionType, g_mplsWanted[chan]);
    if (mode != g_mplsMode[chan]) {
        g_mplsMode[chan] = mode;
        if (mode == 0) KPADDisableMpls((KPADChan)chan);
        else KPADEnableMpls((KPADChan)chan, (WPADMplsMode)mode);
    }

    bool mpls = KPADGetMplsStatus((KPADChan)chan) != WPAD_MPLS_MODE_DISABLE;
    s.extensionType = st.extensionType;
    const bool plus = mpls || WPADIsMplsIntegrated((WPADChan)chan) == 1;  // built in, even while switched off
    s.kind = kindFromExtension(st.extensionType, plus);
    s.stickL = s.stickR = Vec2();
    s.triggerL = s.triggerR = 0;
    s.hasTouch = false;
    s.hasPointer = false;
    s.hasAccel = s.hasGyro = s.hasNunchukAccel = false;

    const bool isPro = st.extensionType == WPAD_EXT_PRO_CONTROLLER;
    if (!isPro) {
        s.hasAccel = true;
        s.accel = finiteOr0(Vec3{st.acc.x, st.acc.y, st.acc.z});
        s.hasPointer = true;
        s.pointerValid = st.posValid > 0;
        s.pointer = {finiteOr0(st.pos.x), finiteOr0(st.pos.y)};
    }
    s.hasOrient = false;
    if (mpls && !isPro) {
        // MotionPlus speed: 1.0 = one turn (360 degrees) per second.
        s.hasGyro = true;
        s.gyro = finiteOr0(Vec3{st.mplus.vel.x * 360.f, st.mplus.vel.y * 360.f, st.mplus.vel.z * 360.f});
        auto vec = [](const KPADVec3D& v) { return finiteOr0(Vec3{v.x, v.y, v.z}); };
        s.orient = Mat3{vec(st.mplus.dir.x), vec(st.mplus.dir.y), vec(st.mplus.dir.z)};
        s.hasOrient = true;
    }

    uint32_t core = 0, ext = 0;  // press edges across all samples
    for (uint32_t i = 0; i < n; ++i) {
        core |= buf[i].trigger;
        switch (st.extensionType) {
            case WPAD_EXT_NUNCHUK: case WPAD_EXT_MPLUS_NUNCHUK: ext |= buf[i].nunchuk.trigger; break;
            case WPAD_EXT_CLASSIC: case WPAD_EXT_MPLUS_CLASSIC: ext |= buf[i].classic.trigger; break;
            case WPAD_EXT_PRO_CONTROLLER: ext |= buf[i].pro.trigger; break;
            default: break;
        }
    }

    switch (st.extensionType) {
        case WPAD_EXT_NUNCHUK:
        case WPAD_EXT_MPLUS_NUNCHUK:
            s.pressedSince = mapKpadNunchuk(core, ext);
            s.rawButtons = st.hold;
            s.buttons = mapKpadNunchuk(st.hold, st.nunchuk.hold);
            s.stickL = clampStick(st.nunchuk.stick.x, st.nunchuk.stick.y);
            s.hasNunchukAccel = true;
            s.nunchukAccel = finiteOr0(Vec3{st.nunchuk.acc.x, st.nunchuk.acc.y, st.nunchuk.acc.z});
            break;
        case WPAD_EXT_CLASSIC:
        case WPAD_EXT_MPLUS_CLASSIC:
            s.pressedSince = mapKpadClassic(ext);
            s.rawButtons = st.classic.hold;
            s.buttons = mapKpadClassic(st.classic.hold);
            s.stickL = clampStick(st.classic.leftStick.x, st.classic.leftStick.y);
            s.stickR = clampStick(st.classic.rightStick.x, st.classic.rightStick.y);
            s.triggerL = finiteOr0(st.classic.leftTrigger);
            s.triggerR = finiteOr0(st.classic.rightTrigger);
            break;
        case WPAD_EXT_PRO_CONTROLLER:
            s.pressedSince = mapKpadPro(ext);
            s.rawButtons = st.pro.hold;
            s.buttons = mapKpadPro(st.pro.hold);
            s.stickL = clampStick(st.pro.leftStick.x, st.pro.leftStick.y);
            s.stickR = clampStick(st.pro.rightStick.x, st.pro.rightStick.y);
            break;
        default:
            s.pressedSince = mapKpadCore(core);
            s.rawButtons = st.hold;
            s.buttons = mapKpadCore(st.hold);
            break;
    }
}

void kpadRumble(int chan, bool on) { WPADControlMotor((WPADChan)chan, on ? TRUE : FALSE); }

void kpadMotionPlus(int chan, bool wanted) { g_mplsWanted[chan] = wanted; }

void kpadLeds(int chan, uint8_t mask) { WPADControlLed((WPADChan)chan, (WPADLed)(mask & 0x0F), nullptr); }

void kpadShutdown() {
    for (int i = 0; i < kChans; ++i) WPADControlMotor((WPADChan)i, FALSE);
    KPADShutdown();
}
}  // namespace input
