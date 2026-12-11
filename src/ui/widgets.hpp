#pragma once
#include <string>
#include "core/stats.hpp"
#include "ui/gfx.hpp"
#include "ui/theme.hpp"

// A GamePad screen tap, in screen pixels (1280x720).
struct Tap {
    bool down = false;  // true only on the frame of a tap (finger lifted, no drag)
    float x = 0, y = 0;
};

// Reusable UI pieces, in the soft pixel-art style of the controller art.
namespace widgets {

// Raised surface: soft shadow, dark outline, light rim on top, face that
// darkens toward the bottom. `edge` replaces the dark outline (e.g. green = done).
void surface(Gfx& g, SDL_FRect rect, float radius, SDL_Color face, bool shadow = true,
             SDL_Color edge = theme::outline);

// Sunken area for graphs, dials and bars: dark at the top, a light lip at the bottom.
void well(Gfx& g, SDL_FRect rect, float radius);

// Big raised panel. Returns the inner area.
SDL_FRect panel(Gfx& g, SDL_FRect rect, SDL_Color fill = theme::card);

// Panel with a title. Returns the area below the title.
SDL_FRect card(Gfx& g, SDL_FRect rect, const std::string& title);

// Horizontal bar. bipolar: value in -1..1 drawn from the center; otherwise 0..1 from the left.
void barH(Gfx& g, SDL_FRect rect, float value, bool bipolar, SDL_Color color);

// Stick view: live position, min/max box and the resting (drift) point.
void stickDial(Gfx& g, SDL_FRect square, Vec2 pos, const StickStats& stats);

// "Label ........ value" row.
void valueRow(Gfx& g, float x, float y, float w, const std::string& label, const std::string& value,
              SDL_Color valueColor);

// Small tag, e.g. "Conectado". Returns its width.
float pill(Gfx& g, float x, float y, const std::string& text, SDL_Color bg, SDL_Color fg);

// Battery icon with 4 segments. level: 0..4, -1 unknown.
void battery(Gfx& g, SDL_FRect rect, int level, int max, bool charging);  // one segment per reported step

// Current time, for short press animations. Call once per frame.
void setClock(double now);
// A button or tab was pressed since the last call (for the navigation sound).
bool takeClick();
void noteClick();

// Button you tap on the GamePad screen. Returns true on the tap.
// After a tap it stays pressed in for a moment, so the touch feels physical.
bool touchButton(Gfx& g, SDL_FRect rect, const std::string& label, SDL_Color color, const Tap& tap,
                 SDL_Color textColor = theme::bg);

}  // namespace widgets
