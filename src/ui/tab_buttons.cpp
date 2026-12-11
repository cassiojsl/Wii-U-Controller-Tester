// Buttons tab: every button of the controller, live, with press counts.
#include <algorithm>
#include "core/hotspots.hpp"
#include "core/names.hpp"
#include "ui/format.hpp"
#include "core/i18n.hpp"
#include "ui/tabs.hpp"
#include "ui/theme.hpp"

void drawButtonsTab(const TabContext& c) {
    Gfx& g = c.g;
    const float P = theme::kPx;
    SDL_FRect in = widgets::card(g, c.area, tr(S_TabButtons));

    // Buttons this controller has, in a fixed order.
    const uint32_t mask = buttonsOf(c.d.snap.kind);
    int total = 0, tested = 0;
    for (int b = 0; b < kBtnCount; ++b)
        if (mask & (1u << b)) {
            ++total;
            if (c.d.pressedEver & (1u << b)) ++tested;
        }

    // Progress: how many buttons were pressed at least once.
    g.text(fmt(tr(S_Tested), tested, total), in.x, in.y, 22, tested == total ? theme::good : theme::text, Align::Left, true);
    widgets::barH(g, {in.x, in.y + 32, in.w, 3 * P}, total ? (float)tested / total : 0, false, theme::good);

    // Grid of buttons.
    const int cols = 4;
    const float gap = 2 * P, cw = (in.w - gap * (cols - 1)) / cols, ch = 54;
    int i = 0;
    for (int b = 0; b < kBtnCount; ++b) {
        const uint32_t btn = 1u << b;
        if (!(mask & btn)) continue;
        SDL_FRect rc{in.x + (i % cols) * (cw + gap), in.y + 56 + (i / cols) * (ch + gap), cw, ch};
        ++i;
        const bool down = c.d.snap.buttons & btn;
        const bool ever = c.d.pressedEver & btn;
        widgets::surface(g, rc, 3 * P, down ? theme::accent : theme::cardHi, !down, ever ? theme::good : theme::outline);
        g.text(btnNameFor(c.d.snap.kind, btn), rc.x + 4 * P, rc.y + 6, 22, down ? theme::bg : theme::text, Align::Left, true);
        g.text(fmt("x%u", c.d.pressCount[b]), rc.x + rc.w - 4 * P, rc.y + 28, 18, down ? theme::bg : theme::textDim, Align::Right);
    }

    if (widgets::touchButton(g, {in.x, in.y + in.h - 40, 150, 40}, tr(S_Reset), theme::warn, c.tap)) c.reg.resetStats(c.device);
    g.text(tr(S_GreenHint), in.x + in.w, in.y + in.h - 30, 18, theme::textDim, Align::Right);
}
