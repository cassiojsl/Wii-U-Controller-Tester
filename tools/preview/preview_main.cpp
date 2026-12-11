// Host-only preview: draws app screens with fake controllers into PNG files.
//   make preview  ->  build/preview/*.png
#include <algorithm>
#include "core/orient.hpp"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>
#include <cstdlib>
#include "core/i18n.hpp"
#include "core/nav.hpp"
#include "core/registry.hpp"
#include "ui/app.hpp"
#include "ui/gfx.hpp"
#include "ui/theme.hpp"

static std::string gOutDir = "build/preview/";

namespace {

struct Preview {
    SDL_Surface* surf = nullptr;
    SDL_Renderer* ren = nullptr;
    Gfx gfx;
};

// Fake controllers for one screenshot. `tick(frame, snaps)` sets the inputs of each frame.
using Tick = std::function<void(int frame, Snapshot* snaps)>;

// Extra taps for the next shot: {frame, x, y}.
struct FakeTap { int frame; float x, y; };
std::vector<FakeTap> gTaps;
struct FakeShortcut { bool combo = false; float exit = 0; };
FakeShortcut gShortcut;  // shortcut pop-ups shown in the next shot
bool gCamera = false;    // show a stand-in camera picture (color bars) in the next shot
float gMic = -1;         // GamePad mic meter shown in the next shot; -1 = mic not available
ClassicModel gClassic = ClassicModel::Pro;  // Classic model picked in the next shot

bool shoot(Preview& p, const std::string& name, int tab, int frames, const Tick& tick) {
    Registry reg;
    App app;
    // Stand-in GamePad details: the preview has no GamePad to ask.
    app.setClassicModel(gClassic);
    GamePadInfo& info = app.padInfo();
    info.ok = true;
    info.firmware = info.firmwareSlot = 0x190C0117;
    info.board = 11;
    info.chip = 0x41;
    info.uic = 0x00000035;
    const uint8_t mac[6] = {0x00, 0x22, 0xAA, 0x12, 0x34, 0x56};
    for (int i = 0; i < 6; ++i) info.mac[i] = mac[i];
    Snapshot snaps[kRegistryDevices];
    for (int f = 0; f < frames; ++f) {
        const double now = 10.0 + f / 60.0;
        tick(f, snaps);
        for (auto& s : snaps) if (s.connected) s.sampleSeq = f + 1;
        reg.update(snaps, kRegistryDevices, now);
        // First frame: tap the wanted tab.
        Tap tap;
        if (f == 0) {
            SDL_FRectLite r = tabRect(tab, reg.device(reg.selectedIndex()).snap.kind);
            tap = {true, r.x + r.w / 2, r.y + r.h / 2};
        }
        for (const FakeTap& t : gTaps) if (t.frame == f) tap = {true, t.x, t.y};
        if (f == frames - 1 && tab == TabBatteryRumble) reg.setRumble(reg.selectedIndex(), true, now - 1.2);
        app.setShortcutState(gShortcut.combo, gShortcut.exit);
        app.setMic(gMic >= 0, gMic, gMic + 0.12f);
        if (gCamera && f == 0) {
            // Color bars stand in for the camera: the preview has no camera.
            CameraState& cam = app.camera();
            const uint8_t bars[7][3] = {{235, 235, 235}, {235, 235, 16}, {16, 235, 235}, {16, 235, 16},
                                        {235, 16, 235}, {235, 16, 16}, {16, 16, 235}};
            cam.w = 320;
            cam.h = 240;
            cam.rgba.resize(320 * 240 * 4);
            for (int i = 0; i < 320 * 240; ++i) {
                const uint8_t* b = bars[(i % 320) * 7 / 320];
                uint8_t* px = &cam.rgba[i * 4];
                px[0] = b[0], px[1] = b[1], px[2] = b[2], px[3] = 255;
            }
            cam.status = CameraState::Live;
            cam.fresh = true;
            cam.fps = 30;
        }
        app.frame(p.gfx, reg, tap, now);
    }
    gTaps.clear();
    gShortcut = {};
    gMic = -1;
    gCamera = false;
    gClassic = ClassicModel::Pro;
    SDL_RenderPresent(p.ren);
    std::string path = gOutDir + name + ".png";
    bool ok = IMG_SavePNG(p.surf, path.c_str()) == 0;
    std::printf("%s %s\n", ok ? "wrote" : "FAILED", path.c_str());
    return ok;
}

Snapshot device(DeviceKind kind) {
    Snapshot s;
    s.kind = kind;
    s.connected = true;
    s.battery = 3;
    if (kind == DeviceKind::GamePad) { s.batteryMax = 5; s.battery = 4; }
    return s;
}

void gamepadBase(int f, Snapshot* s) {
    s[0] = device(DeviceKind::GamePad);
    s[0].hasGyro = s[0].hasAccel = s[0].hasTouch = true;
    s[0].gyro = {std::sin(f * 0.07f) * 300, std::cos(f * 0.04f) * 150, std::sin(f * 0.15f) * 60};
    s[0].accel = {std::sin(f * 0.03f) * 0.4f, -1.f + std::cos(f * 0.05f) * 0.1f, std::sin(f * 0.09f) * 0.2f};
    // Starts flat (auto-recenter), then tilts and turns.
    const float t = std::min(f, 120) / 120.f;
    const Mat3 tilt = tiltFromGravity({0.2f * t, -1.f, -0.35f * t});
    const float yaw = 0.45f * t;
    const Mat3 turn{{std::cos(yaw), 0, -std::sin(yaw)}, {0, 1, 0}, {std::sin(yaw), 0, std::cos(yaw)}};
    s[0].orient = mul(turn, tilt);
    s[0].hasOrient = true;
    s[0].stickL = {0.03f, -0.02f};  // a bit of drift at rest
    s[0].stickR = {0.f, 0.01f};
    s[0].volume = 60 + (f * 3) % 180;  // slider being moved
    s[0].headphones = 1;
    s[0].hasMag = true;
    s[0].mag = {0.31f, -0.12f, 0.58f};
    s[1] = device(DeviceKind::ProController);
    s[1].battery = 4;
}

// Saves every frame of a short session to build/preview/anim/, to check animations:
// tap the Motion tab, then the Pro Controller takes over, then tap a button.
bool filmstrip(Preview& p) {
    if (std::system("mkdir -p build/preview/anim") != 0) return false;
    Registry reg;
    App app;
    Snapshot snaps[kRegistryDevices];
    bool ok = true;
    for (int f = 0; f < 90; ++f) {
        const double now = 10.0 + f / 60.0;
        gamepadBase(f, snaps);
        if (f >= 40) snaps[1].buttons = BtnA;  // Pro Controller pressed: it becomes the one on screen
        for (auto& s : snaps) if (s.connected) s.sampleSeq = f + 1;
        reg.update(snaps, kRegistryDevices, now);
        Tap tap;
        const DeviceKind shown = reg.device(reg.selectedIndex()).snap.kind;
        if (f == 5) { SDL_FRectLite r = tabRect(TabMotion, shown); tap = {true, r.x + r.w / 2, r.y + r.h / 2}; }
        if (f == 70) { SDL_FRectLite r = tabRect(TabButtons, shown); tap = {true, r.x + r.w / 2, r.y + r.h / 2}; }
        app.frame(p.gfx, reg, tap, now);
        SDL_RenderPresent(p.ren);
        char path[64];
        std::snprintf(path, sizeof(path), "build/preview/anim/%03d.png", f);
        ok &= IMG_SavePNG(p.surf, path) == 0;
    }
    std::printf("%s build/preview/anim/\n", ok ? "wrote" : "FAILED");
    return ok;
}

}  // namespace

// Optional args: language code (en, pt, es, fr, de, it, nl, ru), then "tabs" (tab bar only) or "battery" (GamePad Battery tab only).
// Classic Controller in both models: the picture follows the button on the GamePad screen.
bool classicShots(Preview& p) {
    auto press = [](int f, Snapshot* s) {
        gamepadBase(f, s);
        s[3] = device(DeviceKind::WiiRemoteClassic);
        s[3].triggerL = 0.55f;
        s[3].buttons = f >= 8 ? (uint32_t)(BtnX | BtnZR | BtnHome) : 0u;
    };
    bool ok = shoot(p, "23_classic_pro", TabButtons, 12, press);
    gClassic = ClassicModel::Original;
    ok &= shoot(p, "24_classic_original", TabButtons, 12, press);
    // Triggers: L is pulled all the way and clicks, then eases off; R rests half way.
    auto pull = [](int f, Snapshot* s) {
        gamepadBase(f, s);
        s[3] = device(DeviceKind::WiiRemoteClassic);
        const float t = std::min(f / 30.f, 1.f);
        s[3].triggerL = f < 50 ? t : 0.55f;
        s[3].buttons = (t >= 0.94f && f < 50) ? (uint32_t)BtnL : 0u;
        s[3].triggerR = 0.4f;
    };
    gClassic = ClassicModel::Original;
    ok &= shoot(p, "26_classic_original_triggers", TabSticks, 60, pull);
    ok &= shoot(p, "27_classic_pro_sticks", TabSticks, 60, pull);  // Pro: no analog part
    gTaps = {{4, 150, 640}};  // tap the model button: the Pro picture turns into the original
    ok &= shoot(p, "25_classic_model_tap", TabButtons, 14, press);
    return ok;
}

int main(int argc, char** argv) {
    static const char* kCodes[kLangCount] = {"en", "pt", "es", "fr", "de", "it", "nl", "ru"};
    if (argc > 1)
        for (int i = 0; i < kLangCount; ++i)
            if (std::string(argv[1]) == kCodes[i]) {
                setLang((Lang)i);
                gOutDir = std::string("build/preview/") + kCodes[i] + "/";
                std::string cmd = "mkdir -p " + gOutDir;
                if (std::system(cmd.c_str()) != 0) return 1;
            }
    Preview p;
    p.surf = SDL_CreateRGBSurfaceWithFormat(0, theme::kScreenW, theme::kScreenH, 32, SDL_PIXELFORMAT_RGBA32);
    p.ren = SDL_CreateSoftwareRenderer(p.surf);
    if (!p.ren || !p.gfx.init(p.ren, "romfs/")) {
        std::printf("init failed: %s\n", SDL_GetError());
        return 1;
    }
    bool ok = true;
    // "<lang> tabs": only the tab bar check, the GamePad (most tabs) on the Camera tab, animation finished.
    if (argc > 2 && std::string(argv[2]) == "tabs") {
        gCamera = true;
        return shoot(p, "tabs", TabCamera, 40, gamepadBase) ? 0 : 1;
    }
    // "<lang> battery": only the GamePad Battery tab.
    if (argc > 2 && std::string(argv[2]) == "new") {  // the GamePad extras
        bool ok = shoot(p, "12_sound", TabSound, 60, gamepadBase);
        ok &= shoot(p, "3_gamepad_motion", TabMotion, 200, gamepadBase);
        ok &= shoot(p, "8_battery_rumble", TabBatteryRumble, 20, gamepadBase);
        ok &= shoot(p, "4_gamepad_touch", TabPointer, 20, gamepadBase);
        gTaps = {{5, 1000, 668}};  // the Screen test button
        ok &= shoot(p, "22_screen_test", TabPointer, 10, gamepadBase);
        return ok ? 0 : 1;
    }
    if (argc > 2 && std::string(argv[2]) == "charging")
        return shoot(p, "battery_charging", TabBatteryRumble, 20, [](int f, Snapshot* s) {
            gamepadBase(f, s);
            s[0].battery = -1;  // the GamePad reports no level while charging
            s[0].charging = true;
        }) ? 0 : 1;
    if (argc > 2 && std::string(argv[2]) == "classic") return classicShots(p) ? 0 : 1;
    if (argc > 2 && std::string(argv[2]) == "battery")
        return shoot(p, "8_battery_rumble", TabBatteryRumble, 20, gamepadBase) ? 0 : 1;

    // GamePad: some buttons pressed over time, A + ZR held at the end.
    ok &= shoot(p, "1_gamepad_buttons", TabButtons, 200, [](int f, Snapshot* s) {
        gamepadBase(f, s);
        const uint32_t seq[] = {BtnB, BtnX, BtnY, BtnL, BtnUp, BtnLeft, BtnPlus, BtnStickL};
        if (f < 160 && f % 20 < 10) s[0].buttons = seq[f / 20];
        if (f >= 190) s[0].buttons = BtnA | BtnZR;
        if (f >= 190) s[0].stickL = {0.62f, 0.45f};
    });

    ok &= shoot(p, "2_gamepad_sticks", TabSticks, 240, [](int f, Snapshot* s) {
        gamepadBase(f, s);
        float a = f * 0.05f;
        if (f > 60) s[0].stickL = {0.97f * std::cos(a), 0.97f * std::sin(a)};
        if (f > 60) s[0].stickR = {0.8f * std::cos(-a), 0.75f * std::sin(-a)};
    });

    ok &= shoot(p, "3_gamepad_motion", TabMotion, 200, gamepadBase);

    // Stylus zigzags over the screen; one band is skipped (looks like a dead area).
    ok &= shoot(p, "4_gamepad_touch", TabPointer, 400, [](int f, Snapshot* s) {
        gamepadBase(f, s);
        if (f < 5) return;
        float x = std::fabs(std::fmod(f * 0.031f, 2.f) - 1.f);
        float y = (f - 5) / 395.f;
        if (y < 0.55f || y > 0.65f) s[0].touch[0] = {0.02f + x * 0.96f, y * 0.98f, 1.f, true};
    });

    // Pro Controller becomes the active device after a button press.
    ok &= shoot(p, "5_pro_buttons", TabButtons, 120, [](int f, Snapshot* s) {
        gamepadBase(f, s);
        if (f > 10 && f % 15 < 7) s[1].buttons = (f / 15) % 2 ? BtnA : BtnR;
        if (f >= 110) s[1].buttons = BtnB | BtnZL;
        if (f >= 100) s[1].stickR = {-0.7f, 0.5f};
    });

    // Wii Remote + Nunchuk pointing at the screen.
    ok &= shoot(p, "6_nunchuk_pointer", TabPointer, 60, [](int f, Snapshot* s) {
        gamepadBase(f, s);
        s[2] = device(DeviceKind::WiiRemoteNunchuk);
        s[2].hasAccel = s[2].hasPointer = true;
        s[2].pointerValid = true;
        s[2].pointer = {0.35f, -0.2f};
        s[2].stickL = f > 40 ? Vec2{-0.6f, 0.55f} : Vec2{0, 0};
        if (f > 50) s[2].buttons = BtnC;
    });

    // Classic Controller with analog triggers.
    ok &= shoot(p, "7_classic_sticks", TabSticks, 120, [](int f, Snapshot* s) {
        gamepadBase(f, s);
        s[3] = device(DeviceKind::WiiRemoteClassic);
        s[3].hasAccel = s[3].hasPointer = true;
        s[3].triggerL = f > 30 ? 0.7f : 0.f;
        s[3].triggerR = 0.25f;
        s[3].stickL = f > 30 ? Vec2{0.5f, -0.6f} : Vec2{0.06f, 0.07f};
        s[3].buttons = f > 100 ? (uint32_t)BtnX : 0u;
    });

    ok &= classicShots(p);

    // The Wii Remote on screen drops out.
    ok &= shoot(p, "11_wiimote_disconnected", TabButtons, 80, [](int f, Snapshot* s) {
        gamepadBase(f, s);
        s[1] = device(DeviceKind::WiiRemote);
        if (f > 5 && f < 30) s[1].buttons = BtnA;
        if (f >= 60) s[1].connected = false;
    });

    ok &= shoot(p, "8_battery_rumble", TabBatteryRumble, 20, gamepadBase);
    // Pick GamePad, Left, Sweep, then Play.
    gTaps = {{2, 1166, 228}, {3, 976, 284}, {4, 1166, 340}, {5, 915, 418}};
    gMic = 0.55f;
    ok &= shoot(p, "12_sound", TabSound, 30, gamepadBase);

    // Wii Remote picked: its own speaker on the Sound tab, LEDs on the Battery tab.
    auto wiimotePicked = [](int f, Snapshot* s) {
        gamepadBase(f, s);
        s[1] = device(DeviceKind::WiiRemote);
        s[1].hasAccel = s[1].hasPointer = true;
        if (f > 2 && f < 6) s[1].buttons = BtnA;
    };
    gCamera = true;
    ok &= shoot(p, "20_camera", TabCamera, 30, gamepadBase);
    ok &= shoot(p, "18_wiimote_sound", TabSound, 20, wiimotePicked);
    ok &= shoot(p, "19_wiimote_leds", TabBatteryRumble, 20, wiimotePicked);
    ok &= shoot(p, "9_data", TabStats, 300, gamepadBase);
    gShortcut = {true, 0.6f};
    ok &= shoot(p, "13_shortcuts", TabButtons, 10, gamepadBase);

    // Plain Wii Remote (no MotionPlus) on the motion tab.
    ok &= shoot(p, "10_wiimote_motion", TabMotion, 200, [](int f, Snapshot* s) {
        gamepadBase(f, s);
        s[2] = device(DeviceKind::WiiRemote);
        s[2].hasAccel = s[2].hasPointer = true;
        s[2].accel = {std::sin(f * 0.1f), std::cos(f * 0.06f) * 0.5f, -1.f};
        if (f == 5) s[2].buttons = BtnTwo;
    });

    // Wii Remote + Nunchuk on the motion tab: one cube for each.
    ok &= shoot(p, "16_nunchuk_motion", TabMotion, 200, [](int f, Snapshot* s) {
        gamepadBase(f, s);
        s[2] = device(DeviceKind::WiiRemoteNunchuk);
        s[2].hasAccel = s[2].hasPointer = s[2].hasNunchukAccel = true;
        s[2].accel = {std::sin(f * 0.1f) * 0.5f, -0.8f, -0.5f};
        s[2].nunchukAccel = {-0.6f, -0.7f, std::cos(f * 0.07f) * 0.4f};
        if (f == 5) s[2].buttons = BtnZ;
    });

    // Same with a Wii MotionPlus: the remote sees turns, the Nunchuk still only tilt.
    ok &= shoot(p, "17_motionplus_nunchuk_motion", TabMotion, 200, [](int f, Snapshot* s) {
        gamepadBase(f, s);
        s[2] = device(DeviceKind::WiiRemoteNunchuk);
        s[2].hasAccel = s[2].hasPointer = s[2].hasNunchukAccel = true;
        s[2].hasGyro = s[2].hasOrient = true;
        s[2].gyro = {std::sin(f * 0.1f) * 40.f, 12.5f, -3.2f};
        s[2].accel = {0.3f, -0.9f, -0.2f};
        s[2].nunchukAccel = {-0.6f, -0.7f, std::cos(f * 0.07f) * 0.4f};
        if (f == 5) s[2].buttons = BtnC;  // used last, so it is the one on screen
    });

    // GameCube controller on the adapter's first port: sticks and half-pressed triggers.
    auto gamecube = [](int f, Snapshot* s) {
        gamepadBase(f, s);
        s[5] = device(DeviceKind::GameCube);
        s[5].battery = -1;
        s[5].stickL = {0.62f, 0.35f};
        s[5].stickR = {-0.2f, -0.55f};
        s[5].triggerL = 0.55f;
        s[5].triggerR = 0.12f;
        if (f == 5) s[5].buttons = BtnA;
        if (f >= 8) s[5].buttons = BtnZ | BtnL;
    };
    ok &= shoot(p, "14_gamecube_buttons", TabButtons, 10, gamecube);
    ok &= shoot(p, "15_gamecube_sticks", TabSticks, 10, gamecube);

    if (argc > 1 && std::string(argv[1]) == "anim") ok &= filmstrip(p);

    p.gfx.shutdown();
    SDL_DestroyRenderer(p.ren);
    SDL_FreeSurface(p.surf);
    return ok ? 0 : 1;
}
