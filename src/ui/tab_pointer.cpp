// Pointer/Touch tab: GamePad touch screen, or Wii Remote IR pointer.
#include <algorithm>
#include "ui/format.hpp"
#include "core/i18n.hpp"
#include "ui/tabs.hpp"
#include "ui/theme.hpp"

namespace {
// A 16:9 box that fills the width of the area.
SDL_FRect screenBox(SDL_FRect in) {
    float w = in.w, h = w * 9 / 16;
    return {in.x, in.y + 8, w, h};
}

void drawTouch(Gfx& g, SDL_FRect in, const DeviceState& d) {
    const Snapshot& s = d.snap;
    const float P = theme::kPx;
    SDL_FRect box = screenBox(in);
    widgets::well(g, {box.x - P, box.y - P, box.w + 2 * P, box.h + 2 * P}, 2 * P);
    // Every spot touched so far. Gaps in the trail = dead areas.
    const TouchCoverage& cov = d.touchCover;
    const float cw = box.w / TouchCoverage::kCols, ch = box.h / TouchCoverage::kRows;
    for (int row = 0; row < TouchCoverage::kRows; ++row)
        for (int col = 0; col < TouchCoverage::kCols; ++col)
            if (cov.covered(col, row)) g.fillRect({box.x + col * cw, box.y + row * ch, cw, ch}, theme::accentSoft);
    for (int i = 1; i < 4; ++i) {  // grid to spot dead zones
        g.fillRect({box.x + box.w * i / 4, box.y, 1, box.h}, theme::line);
        g.fillRect({box.x, box.y + box.h * i / 4, box.w, 1}, theme::line);
    }

    const TouchPoint& t = s.touch[0];
    float ty = box.y + box.h + 16;
    if (t.valid) {
        float x = box.x + t.x * box.w, y = box.y + t.y * box.h;
        g.circle(x, y, 8 * P, theme::accentSoft);
        g.circle(x, y, 3 * P, theme::accent);
        widgets::valueRow(g, in.x, ty, in.w, tr(S_Position), fmt("%4d, %3d", (int)(t.x * 1280), (int)(t.y * 720)), theme::text);
    } else {
        widgets::valueRow(g, in.x, ty, in.w, tr(S_Position), tr(S_NoTouch), theme::textDim);
    }
    widgets::valueRow(g, in.x, ty + 30, in.w, fmt(tr(S_Covered), cov.percent()), "", theme::text);
    g.text(tr(S_TouchHint1), in.x, ty + 64, 18, theme::textDim);
    g.text(tr(S_TouchHint2), in.x, ty + 88, 18, theme::textDim);
}

void drawPointer(Gfx& g, SDL_FRect in, const Snapshot& s) {
    const float P = theme::kPx;
    SDL_FRect box = screenBox(in);
    widgets::well(g, {box.x - P, box.y - P, box.w + 2 * P, box.h + 2 * P}, 2 * P);
    g.roundRect({box.x + box.w / 2 - 40, box.y + box.h - 4 * P, 80, 2 * P}, P, theme::textDim);  // sensor bar

    float ty = box.y + box.h + 16;
    if (s.pointerValid) {
        // KPAD pointer: -1..1 on both axes, +y down.
        float x = box.x + (std::clamp(s.pointer.x, -1.f, 1.f) + 1) / 2 * box.w;
        float y = box.y + (std::clamp(s.pointer.y, -1.f, 1.f) + 1) / 2 * box.h;
        g.ring(x, y, 7 * P, P, theme::accent);
        g.roundRect({x - 1.5f, y - 5 * P, 3, 10 * P}, 1.5f, theme::accent);
        g.roundRect({x - 5 * P, y - 1.5f, 10 * P, 3}, 1.5f, theme::accent);
        widgets::valueRow(g, in.x, ty, in.w, tr(S_Pointer), fmt("%+.2f, %+.2f", s.pointer.x, s.pointer.y), theme::text);
    } else {
        g.text(tr(S_IROff), box.x + box.w / 2, box.y + box.h / 2 - 12, 24, theme::warn, Align::Center, true);
        widgets::valueRow(g, in.x, ty, in.w, tr(S_Pointer), tr(S_NoSignal), theme::textDim);
    }
    g.text(tr(S_SensorBarHint), in.x, ty + 34, 18, theme::textDim);
}
}  // namespace

void drawPointerTab(const TabContext& c) {
    const Snapshot& s = c.d.snap;
    if (s.hasTouch) {
        SDL_FRect in = widgets::card(c.g, c.area, tr(S_TouchScreen));
        drawTouch(c.g, in, c.d);
        if (widgets::touchButton(c.g, {in.x, in.y + in.h - 40, 150, 40}, tr(S_Reset), theme::warn, c.tap)) c.reg.resetStats(c.device);
        // Full-screen colors for dead pixels; the App draws it over everything.
        if (widgets::touchButton(c.g, {in.x + 162, in.y + in.h - 40, in.w - 162, 40}, tr(S_ScreenTest), theme::accent, c.tap))
            c.screen.start();
    } else if (s.hasPointer) {
        drawPointer(c.g, widgets::card(c.g, c.area, tr(S_IRPointer)), s);
    } else {
        SDL_FRect in = widgets::card(c.g, c.area, tr(S_TabPointer));
        c.g.text(tr(S_NoPointer), in.x, in.y + 10, 20, theme::textDim);
    }
}
