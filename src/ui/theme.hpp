#pragma once
#include <SDL2/SDL.h>
#include <cmath>

// App look: soft pixel art on a dark slate background, matching the controller art.
namespace theme {
constexpr int kPx = 3;  // base spacing unit, in screen pixels

// Slate blues taken from the hand-drawn controller art.
constexpr SDL_Color bg{15, 18, 26, 255};
constexpr SDL_Color grid{20, 24, 34, 255};        // faint background grid
constexpr SDL_Color panel{24, 28, 40, 255};
constexpr SDL_Color card{33, 38, 54, 255};
constexpr SDL_Color cardHi{45, 51, 72, 255};
constexpr SDL_Color border{64, 72, 100, 255};
constexpr SDL_Color outline{7, 9, 14, 255};       // dark edge around every surface
constexpr SDL_Color shadow{0, 0, 0, 110};
constexpr SDL_Color line{44, 50, 72, 255};
constexpr SDL_Color text{236, 240, 250, 255};
constexpr SDL_Color textDim{138, 148, 178, 255};
constexpr SDL_Color accent{62, 232, 255, 255};      // cyan
constexpr SDL_Color accentSoft{62, 232, 255, 80};
constexpr SDL_Color accent2{255, 79, 216, 255};     // magenta
constexpr SDL_Color wiiuBlue{40, 150, 255, 255};    // HOME button blue
constexpr SDL_Color good{157, 255, 92, 255};        // lime
constexpr SDL_Color warn{255, 194, 62, 255};        // amber
constexpr SDL_Color bolt{255, 226, 64, 255};        // charging bolt
constexpr SDL_Color bad{255, 90, 110, 255};         // red
constexpr SDL_Color axisX{255, 90, 110, 255};
constexpr SDL_Color axisY{157, 255, 92, 255};
constexpr SDL_Color axisZ{62, 160, 255, 255};

// Blend two colors: t = 0 gives a, t = 1 gives b.
inline SDL_Color mix(SDL_Color a, SDL_Color b, float t) {
    auto m = [t](Uint8 x, Uint8 y) { return (Uint8)std::lround(x + (y - x) * t); };
    return {m(a.r, b.r), m(a.g, b.g), m(a.b, b.b), a.a};
}
inline SDL_Color lighter(SDL_Color c, float t) { return mix(c, {255, 255, 255, 255}, t); }
inline SDL_Color darker(SDL_Color c, float t) { return mix(c, {0, 0, 0, 255}, t); }

constexpr int kScreenW = 1280;
constexpr int kScreenH = 720;
}  // namespace theme
