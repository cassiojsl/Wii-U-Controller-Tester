#pragma once
#include "core/gamepad_info.hpp"
#include "core/hotspots.hpp"
#include "core/screen_test.hpp"
#include <vector>
#include "core/anim.hpp"
#include "core/registry.hpp"
#include "core/sound_test.hpp"
#include "ui/gfx.hpp"
#include "ui/widgets.hpp"

// Sound choices made on screen; main.cpp sends them to the audio hardware.
struct SoundState {
    bool musicOn = true;
    bool testing = false;  // speaker test playing
    SoundSide side = SoundSide::Both;
    Tone tone = Tone::Beep;
    bool remoteTesting = false;  // beep on the Wii Remote's own speaker
    // GamePad microphone, filled in by main.cpp: loudness on a 0..1 meter scale.
    bool micOk = false;
    float micMeter = 0, micPeak = 0;
};

// GamePad camera, filled in by main.cpp. Pixels are RGBA, kept between frames.
struct CameraState {
    enum Status { Off, Starting, Live, Failed } status = Off;
    int error = 0;              // camera library error code when Failed
    std::vector<uint8_t> rgba;  // last picture
    int w = 0, h = 0;
    bool fresh = false;         // new picture not yet uploaded
    float fps = 0;
};

// Player LED test on the Battery tab: the LEDs lit on the controller on screen.
struct LedState {
    int device = -1;   // device the mask belongs to; another device starts from its player LED
    uint8_t mask = 0;
    bool sensorBar = false;  // GamePad: infrared sensor bar test
    int homeLed = -1;        // GamePad: HOME button LED pattern under test, -1 = off
};

// The whole screen: header, tab bar, the controller in use (big) and the active tab.
class App {
public:
    void frame(Gfx& g, Registry& reg, const Tap& tap, double now);
    int tab() const { return tab_; }
    void stepTab(int dir, double now);  // next (+1) / previous (-1) tab, from a controller shortcut
    void setShortcutState(bool comboHeld, float exitProgress) { combo_ = comboHeld; exitProgress_ = exitProgress; }
    const SoundState& sound() const { return sound_; }
    const LedState& leds() const { return leds_; }
    CameraState& camera() { return camera_; }
    GamePadInfo& padInfo() { return padInfo_; }
    ClassicModel classicModel() const { return classic_; }
    void setClassicModel(ClassicModel m) { classic_ = m; }
    bool screenTestActive() const { return screen_.active(); }
    void screenTestKey(bool next, bool back) { if (back) screen_.stop(); else if (next) screen_.next(); }
    void setMic(bool ok, float meter, float peak) { sound_.micOk = ok; sound_.micMeter = meter; sound_.micPeak = peak; }

private:
    void selectTab(int tab, double now);
    void drawBackground(Gfx& g);
    float drawLogo(Gfx& g, float x, float y);
    void drawHeader(Gfx& g, Registry& reg, const Tap& tap);
    void drawTabBar(Gfx& g, const Tap& tap, double now);
    void drawController(Gfx& g, const DeviceState& d, SDL_FRect rect, const Tap& tap);
    void drawShortcutHints(Gfx& g);
    void drawFooter(Gfx& g);
    void drawScreenTest(Gfx& g, const Tap& tap, double now);

    int tab_ = 0;
    ClassicModel classic_ = ClassicModel::Pro;  // the console cannot tell the two Classic models apart
    DeviceKind kind_ = DeviceKind::Unknown;  // controller on screen: decides which tabs exist
    bool combo_ = false;        // + and - held: show the tab shortcut hint
    float exitProgress_ = 0;    // HOME held: 0..1 toward exit
    SoundState sound_;
    LedState leds_;
    CameraState camera_;
    GamePadInfo padInfo_;
    ScreenTest screen_;
    int screenStep_ = -1;     // step shown last frame, to time the hint
    double screenSince_ = 0;  // when that step began

    // Animations
    int prevTab_ = 0;     // tab the highlight slides from
    int lastDevice_ = -1;
    Tween tabAnim_{0.22};
    Tween deviceAnim_{0.25};
};
