#pragma once
#include "core/snapshot.hpp"

// Screen layout shared by drawing and touch hit-testing (1280x720 pixels).
struct SDL_FRectLite { float x, y, w, h; };

enum Tab { TabButtons, TabSticks, TabMotion, TabPointer, TabBatteryRumble, TabSound, TabCamera, TabStats, kTabCount };

const char* tabName(int tab);

// Tabs depend on the controller: no Sticks tab for a bare Wii Remote,
// no Motion/Pointer/Sound for the Pro Controller, and so on.
bool tabAvailable(int tab, DeviceKind kind);
// The Wii U HOME menu opens on every tab but Buttons, where HOME is a button under test.
bool systemHomeMenu(int tab);
int tabFor(int tab, DeviceKind kind);             // tab, or Buttons when it is hidden
int stepTab(int tab, int dir, DeviceKind kind);   // next (+1) / previous (-1) visible tab, wrapping

SDL_FRectLite tabRect(int tab, DeviceKind kind);  // visible tabs share the bar; hidden = empty rect
int tabAt(float x, float y, DeviceKind kind);     // tab under a screen point, or -1
bool hit(SDL_FRectLite r, float x, float y);
