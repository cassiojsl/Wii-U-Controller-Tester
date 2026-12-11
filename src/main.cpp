// Wii U Controller Tester: controller tester (Aroma .wuhb).
#include <SDL2/SDL.h>
#include <algorithm>
#include "core/i18n.hpp"
#include "core/leds.hpp"
#include "core/nav.hpp"
#include "core/registry.hpp"
#include "core/shortcuts.hpp"
#include "core/touch.hpp"
#include "platform/audio.hpp"
#include "platform/camera.hpp"
#include "platform/input.hpp"
#include "platform/lifecycle.hpp"
#include "platform/drc_led.hpp"
#include "platform/mic.hpp"
#include "platform/remote_speaker.hpp"
#include "platform/system_language.hpp"
#include "ui/app.hpp"
#include "ui/gfx.hpp"
#include "ui/theme.hpp"

static_assert(input::kMaxDevices == kRegistryDevices, "input and registry must track the same devices");
static_assert(input::kFirstKpad == 1 && input::kKpadDevices == 4, "ledChannel() assumes devices 1..4 are KPAD 0..3");

namespace {
// Where the .wuhb "content" folder can be found. Tried in order.
const char* kAssetRoots[] = {"/vol/content/", "fs:/vol/content/", "romfs:/"};

double seconds() { return SDL_GetTicks() / 1000.0; }

bool initGfx(Gfx& gfx, SDL_Renderer* ren) {
    for (const char* root : kAssetRoots) {
        if (gfx.init(ren, root)) return true;
        gfx.shutdown();
    }
    return false;
}

// Plain red screen if the font/images could not be loaded.
// Set when the HOME menu takes the screen; motors and sound are already off by then.
bool g_wentBackground = false;
void goQuiet() {
    for (int i = 0; i < input::kMaxDevices; ++i) input::rumble(i, false);
    audio::silence();
    remote_speaker::play(-1);
    mic::setActive(false);
    camera::setActive(false);
    g_wentBackground = true;
}

void drawAssetError(SDL_Renderer* ren) {
    SDL_SetRenderDrawColor(ren, 120, 20, 30, 255);
    SDL_RenderClear(ren);
}
}  // namespace

int main(int, char**) {
    if (!lifecycle::init()) return 1;
    setLang(langFromWiiU(systemLanguageCode()));  // English unless the console uses a supported language
    SDL_Window* win = SDL_CreateWindow("Wii U Controller Tester", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                                       theme::kScreenW, theme::kScreenH, 0);
    SDL_Renderer* ren = win ? SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED) : nullptr;
    if (!ren) {
        if (win) SDL_DestroyWindow(win);
        lifecycle::shutdown();
        return 1;
    }
    SDL_RenderSetLogicalSize(ren, theme::kScreenW, theme::kScreenH);

    Gfx gfx;
    const bool assetsOk = initGfx(gfx, ren);
    input::init();
    audio::init();
    remote_speaker::init();
    lifecycle::onBackground(goQuiet);

    Snapshot snaps[input::kMaxDevices];
    Registry reg;
    App app;
    bool rumbleOn[input::kMaxDevices] = {};
    double nextInfoRead = 0;  // when to ask the GamePad for its firmware details
    uint8_t ledsSent[input::kKpadDevices];  // LEDs last sent to each Wii Remote / Pro
    for (int k = 0; k < input::kKpadDevices; ++k) ledsSent[k] = playerLed(k);
    float micPeak = 0;
    int camFrames = 0;         // camera pictures in the current second, for the fps readout
    double camSecond = 0;
    TapTracker taps;
    Shortcuts shortcuts;

    while (lifecycle::running()) {
        const double now = seconds();
        input::poll(snaps);
        reg.update(snaps, input::kMaxDevices, now);

        // Rumble never survives a trip to the HOME menu.
        if (g_wentBackground) {
            g_wentBackground = false;
            reg.stopAllRumble();
            for (bool& on : rumbleOn) on = false;
        }

        // Controller shortcuts, read from the controller in use. On the Buttons tab HOME is a
        // button under test: the Wii U HOME menu is off there and holding HOME exits.
        const bool homeMenu = systemHomeMenu(app.tab());
        lifecycle::setHomeMenu(homeMenu);
        const Snapshot& inUse = reg.device(reg.selectedIndex()).snap;
        const Shortcuts::Result sc = shortcuts.update(shortcutButtons(inUse.kind, inUse.buttons, homeMenu), now);
        if (app.screenTestActive()) {
            app.screenTestKey(inUse.pressedSince & BtnA, inUse.pressedSince & BtnB);  // A: next color, B: exit
        } else if (sc.tabStep) {
            app.stepTab(sc.tabStep, now);
        }
        if (sc.exit) lifecycle::exitToMenu();
        app.setShortcutState(shortcuts.comboHeld(), shortcuts.exitProgress(now));

        // Buttons react when the finger lifts without dragging, so the touch test never presses them.
        const TouchPoint& t = snaps[0].touch[0];
        Tap tap;
        tap.down = taps.update(t.valid, t.x * theme::kScreenW, t.y * theme::kScreenH);
        tap.x = taps.x;
        tap.y = taps.y;

        if (assetsOk) app.frame(gfx, reg, tap, now);
        else drawAssetError(ren);
        SDL_RenderPresent(ren);

        // Sound: music in the background, speaker test only on the Sound tab.
        const SoundState& snd = app.sound();
        const bool fg = lifecycle::foreground();
        audio::setOutput(fg);
        audio::setMusic(musicShouldPlay(snd.musicOn, app.tab() == TabSound, fg));
        if (widgets::takeClick()) audio::click();
        const int sel = reg.selectedIndex();
        const DeviceKind selKind = reg.device(sel).snap.kind;
        const bool soundTab = fg && app.tab() == TabSound;
        audio::setTest(snd.testing && soundTab && selKind == DeviceKind::GamePad, snd.tone, soundGains(snd.side));
        remote_speaker::play(snd.remoteTesting && soundTab && hasRemoteSpeaker(selKind) ? ledChannel(sel) : -1);

        // GamePad microphone: open only while its meter is on screen. The peak mark falls slowly.
        mic::setActive(soundTab && selKind == DeviceKind::GamePad);
        MicLevel level;
        const bool micOk = mic::read(level);
        const float meter = micOk ? micMeter(level.rms) : 0;
        micPeak = std::max(micMeter(level.peak) * micOk, micPeak - 0.01f);
        app.setMic(micOk, meter, std::max(micPeak, 0.f));

        // GamePad camera: on only while its tab is on screen.
        CameraState& cam = app.camera();
        camera::setActive(fg && app.tab() == TabCamera && selKind == DeviceKind::GamePad);
        if (cam.rgba.empty()) cam.rgba.resize(camera::kOutW * camera::kOutH * 4);
        if (camera::takeFrame(cam.rgba.data())) {
            cam.w = camera::kOutW;
            cam.h = camera::kOutH;
            cam.fresh = true;
            ++camFrames;
        }
        if (now - camSecond >= 1.0) {
            cam.fps = (float)(camFrames / (now - camSecond));
            camFrames = 0;
            camSecond = now;
        }
        const camera::State cs = camera::state();
        cam.status = cs == camera::State::Live ? CameraState::Live : cs == camera::State::Starting ? CameraState::Starting
                   : cs == camera::State::Failed ? CameraState::Failed : CameraState::Off;
        cam.error = camera::lastError();

        // Wii Remote: MotionPlus only for the motion test; the GamePad sensor bar for pointing.
        for (int k = 0; k < input::kKpadDevices; ++k) {
            const int dev = input::kFirstKpad + k;
            input::setMotionPlus(dev, fg && app.tab() == TabMotion && sel == dev);
        }
        const bool pointing = hasRemoteSpeaker(selKind) && app.tab() == TabPointer;  // a Wii Remote aims at the GamePad
        const bool barTest = selKind == DeviceKind::GamePad && app.tab() == TabBatteryRumble && app.leds().sensorBar;
        input::setSensorBar(fg && (pointing || barTest));
        const bool ledTab = fg && selKind == DeviceKind::GamePad && app.tab() == TabBatteryRumble;
        drc_led::set(ledTab ? app.leds().homeLed : -1);

        // GamePad firmware details: read once, retried every few seconds until it answers.
        if (!app.padInfo().ok && now >= nextInfoRead) {
            app.padInfo() = input::readGamePadInfo();
            nextInfoRead = now + 5.0;
        }

        // LEDs: the test pattern on the Battery tab, the player LED everywhere else.
        for (int k = 0; k < input::kKpadDevices; ++k) {
            const int dev = input::kFirstKpad + k;
            if (!snaps[dev].connected) { ledsSent[k] = playerLed(k); continue; }  // the console resets them on reconnect
            const bool testing = fg && app.tab() == TabBatteryRumble && sel == dev && app.leds().device == dev;
            const uint8_t want = ledsToShow(k, app.leds().mask, testing);
            if (want != ledsSent[k]) {
                input::setLeds(dev, want);
                ledsSent[k] = want;
            }
        }

        // Send rumble changes to the hardware.
        for (int i = 0; i < input::kMaxDevices; ++i)
            if (reg.motorOn(i, now) != rumbleOn[i]) {  // the pattern switches the motor on and off
                rumbleOn[i] = reg.motorOn(i, now);
                input::rumble(i, rumbleOn[i]);
            }
    }

    for (int k = 0; k < input::kKpadDevices; ++k)
        if (ledsSent[k] != playerLed(k)) input::setLeds(input::kFirstKpad + k, playerLed(k));
    drc_led::shutdown();
    mic::shutdown();
    camera::setActive(false);
    remote_speaker::shutdown();
    audio::shutdown();
    input::shutdown();
    gfx.shutdown();
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    lifecycle::shutdown();
    return 0;
}
