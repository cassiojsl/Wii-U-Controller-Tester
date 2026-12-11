#include "ui/widgets.hpp"

#include <algorithm>
#include <cmath>
#include <vector>
#include "ui/theme.hpp"

namespace widgets {
namespace {
constexpr float P = theme::kPx;
using theme::darker;
using theme::lighter;

SDL_FRect inset(SDL_FRect r, float d) { return {r.x + d, r.y + d, r.w - 2 * d, r.h - 2 * d}; }
}  // namespace

void surface(Gfx& g, SDL_FRect rc, float radius, SDL_Color face, bool shadow, SDL_Color edge) {
    if (shadow) {
        g.roundRect({rc.x - 1, rc.y + 3, rc.w + 2, rc.h + 2}, radius + 1, {0, 0, 0, 60});
        g.roundRect({rc.x, rc.y + 2, rc.w, rc.h}, radius, theme::shadow);
    }
    const bool colored = edge.r != theme::outline.r || edge.g != theme::outline.g || edge.b != theme::outline.b;
    const float e = colored ? 2.5f : 1.5f;  // a colored edge is drawn thicker
    g.roundRect(rc, radius, edge);
    // Rim: bright along the top, dark along the bottom.
    g.roundRectV(inset(rc, e), radius - e, lighter(face, 0.3f), darker(face, 0.35f));
    // Face, a little lower than the rim so the top highlight shows.
    g.roundRectV({rc.x + e + 1, rc.y + e + 1.5f, rc.w - 2 * e - 2, rc.h - 2 * e - 2.5f}, radius - e - 1,
                 lighter(face, 0.06f), darker(face, 0.1f));
}

void well(Gfx& g, SDL_FRect rc, float radius) {
    g.roundRectV(rc, radius, theme::outline, lighter(theme::panel, 0.12f));  // light lip at the bottom
    g.roundRectV({rc.x + 1.5f, rc.y + 2, rc.w - 3, rc.h - 3.5f}, radius - 1.5f, darker(theme::panel, 0.45f),
                 darker(theme::panel, 0.15f));
}

SDL_FRect panel(Gfx& g, SDL_FRect rc, SDL_Color fill) {
    surface(g, rc, 14, fill);
    return inset(rc, 6 * P);
}

SDL_FRect card(Gfx& g, SDL_FRect rc, const std::string& title) {
    SDL_FRect in = panel(g, rc);
    if (title.empty()) return in;
    g.text(title, in.x, in.y - 4, 20, theme::accent, Align::Left, true);
    return {in.x, in.y + 32, in.w, in.h - 32};
}

void barH(Gfx& g, SDL_FRect rc, float value, bool bipolar, SDL_Color color) {
    const float r = rc.h / 2;
    well(g, rc, r);
    const SDL_FRect in = inset(rc, 2);
    if (bipolar) {
        float v = std::clamp(value, -1.f, 1.f);
        float mid = in.x + in.w / 2, len = v * in.w / 2;
        if (std::fabs(len) >= 1)
            g.roundRectV(len >= 0 ? SDL_FRect{mid, in.y, len, in.h} : SDL_FRect{mid + len, in.y, -len, in.h}, in.h / 2,
                         lighter(color, 0.25f), darker(color, 0.15f));
        g.roundRect({mid - 1.5f, rc.y - P, 3, rc.h + 2 * P}, 1.5f, theme::text);  // center mark
    } else {
        float w = in.w * std::clamp(value, 0.f, 1.f);
        if (w >= 1) g.roundRectV({in.x, in.y, w, in.h}, in.h / 2, lighter(color, 0.25f), darker(color, 0.15f));
    }
}

void stickDial(Gfx& g, SDL_FRect sq, Vec2 pos, const StickStats& st) {
    const float cx = sq.x + sq.w / 2, cy = sq.y + sq.h / 2, R = sq.w / 2 - 2 * P;
    auto toScreen = [&](float x, float y) { return SDL_FPoint{cx + x * R, cy - y * R}; };  // stick +y is up

    well(g, {cx - R - 2 * P, cy - R - 2 * P, 2 * R + 4 * P, 2 * R + 4 * P}, R + 2 * P);
    g.ring(cx, cy, R * 0.5f, 2, theme::line);
    g.fillRect({cx - R, cy - 1, 2 * R, 2}, theme::line);
    g.fillRect({cx - 1, cy - R, 2, 2 * R}, theme::line);

    // Gate: the farthest point reached in each direction, joined where neighbors are known.
    constexpr int n = StickStats::kGateBins;
    constexpr float kStep = 6.2831853f / n;
    for (int i = 0; i < n; ++i) {
        const float r0 = st.gateRadius(i), r1 = st.gateRadius((i + 1) % n);
        if (r0 <= 0) continue;
        const SDL_FPoint a = toScreen(r0 * std::cos(i * kStep), r0 * std::sin(i * kStep));
        if (r1 > 0) {
            const SDL_FPoint b = toScreen(r1 * std::cos((i + 1) * kStep), r1 * std::sin((i + 1) * kStep));
            g.line(a.x, a.y, b.x, b.y, 3, theme::accent2);
        } else {
            g.circle(a.x, a.y, 2.5f, theme::accent2);
        }
    }

    // Resting point (drift), then the live position.
    Vec2 rest = st.restEstimate();
    SDL_FPoint rp = toScreen(rest.x, rest.y);
    g.roundRect({rp.x - 2 * P, rp.y - 2 * P, 4 * P, 4 * P}, P, theme::warn);
    SDL_FPoint p = toScreen(pos.x, pos.y);
    g.line(cx, cy, p.x, p.y, P, theme::accentSoft);
    g.circle(p.x, p.y, 5 * P + 1.5f, theme::outline);
    g.roundRectV({p.x - 5 * P, p.y - 5 * P, 10 * P, 10 * P}, 5 * P, lighter(theme::accent, 0.3f), darker(theme::accent, 0.2f));
    g.circle(p.x, p.y, 2 * P, theme::text);
}

void valueRow(Gfx& g, float x, float y, float w, const std::string& label, const std::string& value,
              SDL_Color valueColor) {
    g.text(label, x, y, 20, theme::textDim);
    g.text(value, x + w, y, 20, valueColor, Align::Right);
}

float pill(Gfx& g, float x, float y, const std::string& text, SDL_Color bg, SDL_Color fg) {
    float w = g.textWidth(text, 18) + 8 * P;
    surface(g, {x, y, w, 10 * P}, 5 * P, bg, false);
    g.text(text, x + 4 * P, y + 4, 18, fg);
    return w;
}

void battery(Gfx& g, SDL_FRect rc, int level, int max, bool charging) {
    g.roundRect({rc.x + rc.w - P, rc.y + rc.h * 0.3f, 3 * P, rc.h * 0.4f}, P, theme::border);  // tip
    surface(g, rc, 2 * P, theme::border, false);
    well(g, inset(rc, P), P);
    if (max < 1) max = 4;
    if (charging) level = max;  // charging: every segment lit in blue, with a bolt on top
    const float share = level < 0 ? 0.f : (float)level / max;
    SDL_Color c = charging ? theme::accent : share >= 0.7f ? theme::good : share >= 0.4f ? theme::warn : theme::bad;
    const float pad = 2 * P, gap = P, segW = (rc.w - 2 * pad - (max - 1) * gap) / max;  // one segment per step
    for (int i = 0; i < max; ++i)
        if (i < level) g.roundRectV({rc.x + pad + i * (segW + gap), rc.y + pad, segW, rc.h - 2 * pad}, 2,
                                    lighter(c, 0.25f), darker(c, 0.15f));
    if (charging) {
        // Pixel-art lightning bolt: yellow with a dark outline, on the blue segments.
        static const char* const kBolt[] = {"....###", "...###.", "..###..", ".######", "######.",
                                            "..###..", ".###...", ".##....", "##....."};
        constexpr int kRows = 9, kCols = 7;
        const float cell = std::floor(rc.h / (kRows + 4));  // bolt and outline stay inside the frame
        const float bx = std::round(rc.x + rc.w / 2 - kCols * cell / 2), by = std::round(rc.y + rc.h / 2 - kRows * cell / 2);
        auto lit = [&](int r, int col) { return r >= 0 && r < kRows && col >= 0 && col < kCols && kBolt[r][col] == '#'; };
        for (int r = -1; r <= kRows; ++r)
            for (int col = -1; col <= kCols; ++col) {
                bool edge = false;  // any lit neighbor: part of the outline
                for (int dr = -1; dr <= 1; ++dr)
                    for (int dc = -1; dc <= 1; ++dc) edge |= lit(r + dr, col + dc);
                if (edge) g.fillRect({bx + col * cell, by + r * cell, cell, cell}, lit(r, col) ? theme::bolt : theme::bg);
            }
    } else if (level < 0) g.text("?", rc.x + rc.w / 2, rc.y + rc.h / 2 - 12, 22, theme::textDim, Align::Center, true);
}

namespace {
constexpr double kPressSeconds = 0.15;
double g_now = 0;
SDL_FRect g_pressed{0, 0, 0, 0};  // last tapped button
double g_pressedAt = -1;
}  // namespace

void setClock(double now) { g_now = now; }

namespace { bool g_click = false; }
void noteClick() { g_click = true; }
bool takeClick() { const bool c = g_click; g_click = false; return c; }

bool touchButton(Gfx& g, SDL_FRect rc, const std::string& label, SDL_Color color, const Tap& tap, SDL_Color textColor) {
    const bool tapped = tap.down && tap.x >= rc.x && tap.x < rc.x + rc.w && tap.y >= rc.y && tap.y < rc.y + rc.h;
    if (tapped) { g_pressed = rc; g_pressedAt = g_now; noteClick(); }
    const bool down = g_pressedAt >= 0 && g_now - g_pressedAt < kPressSeconds &&
                      g_pressed.x == rc.x && g_pressed.y == rc.y && g_pressed.w == rc.w;

    // Pressed: the button sinks onto its shadow and lights up.
    const SDL_FRect face = down ? SDL_FRect{rc.x, rc.y + 2, rc.w, rc.h} : rc;
    surface(g, face, 3 * P, down ? theme::text : color, !down);
    g.text(label, face.x + face.w / 2, face.y + face.h / 2 - 12, 22, down ? theme::bg : textColor, Align::Center, true);
    return tapped;
}

}  // namespace widgets
