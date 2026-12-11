#pragma once
#include "core/registry.hpp"
#include "ui/app.hpp"
#include "ui/gfx.hpp"
#include "ui/widgets.hpp"

// What every tab needs to draw itself and react to taps.
struct TabContext {
    Gfx& g;
    Registry& reg;
    int device;              // index of the device on screen
    const DeviceState& d;
    SDL_FRect area;          // panel rectangle on the right
    const Tap& tap;
    double now;              // seconds
    SoundState& sound;
    LedState& leds;
    CameraState& camera;
    const GamePadInfo& padInfo;
    ScreenTest& screen;
    ClassicModel classic;    // which Classic Controller the player picked
};

void drawButtonsTab(const TabContext& c);
void drawSticksTab(const TabContext& c);
void drawMotionTab(const TabContext& c);
void drawPointerTab(const TabContext& c);
void drawBatteryTab(const TabContext& c);
void drawSoundTab(const TabContext& c);
void drawCameraTab(const TabContext& c);
void drawStatsTab(const TabContext& c);
