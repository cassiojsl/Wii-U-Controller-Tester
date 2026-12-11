// Motion tab: a cube that turns with the controller, plus the raw sensor values.
#include <algorithm>
#include <cmath>
#include <vector>
#include "core/i18n.hpp"
#include "core/model3d.hpp"
#include "core/orient.hpp"
#include "ui/format.hpp"
#include "ui/tabs.hpp"
#include "ui/theme.hpp"

namespace {
const SDL_Color kAxis[3] = {theme::axisX, theme::axisY, theme::axisZ};

// Each face in a soft pastel of its axis color.
SDL_Color faceColor(Part p) {
    const SDL_Color white{255, 255, 255, 255};
    return theme::mix(white, kAxis[(int)p], 0.6f);
}

// Flat faces with a rounded dark edge, like the outlines in the controller art.
// A thin light line inside the edge gives each face a little shine.
void drawFigure(Gfx& g, const Model& m, SDL_FRect box, const Mat3& rot, float scale) {
    const float cx = box.x + box.w / 2, cy = box.y + box.h / 2;
    for (const Poly2& p : project(m, rot, cx, cy, scale)) {
        g.polygon(p.x, p.y, p.n, theme::mix(theme::outline, faceColor(p.part), 0.55f + 0.45f * p.shade));
        SDL_FPoint edge[Poly2::kMaxPts + 1], shine[Poly2::kMaxPts + 1];
        float mx = 0, my = 0;
        for (int i = 0; i < p.n; ++i) { mx += p.x[i] / p.n; my += p.y[i] / p.n; }
        for (int i = 0; i <= p.n; ++i) {
            const int k = i % p.n;
            edge[i] = {p.x[k], p.y[k]};
            shine[i] = {p.x[k] + (mx - p.x[k]) * 0.12f, p.y[k] + (my - p.y[k]) * 0.12f};
        }
        g.polyline(shine, p.n + 1, 1.5f, SDL_Color{255, 255, 255, (Uint8)(40 + 70 * p.shade)});
        g.polyline(edge, p.n + 1, 3.f, theme::outline);
    }
}

// Soft oval shadow under the cube, so it floats over the floor.
void drawShadow(Gfx& g, float cx, float cy, float rx, float ry) {
    constexpr int kPts = 24;
    for (int layer = 0; layer < 3; ++layer) {
        const float k = 1.f - layer * 0.25f;
        float xs[kPts], ys[kPts];
        for (int i = 0; i < kPts; ++i) {
            const float a = i * 6.2831853f / kPts;
            xs[i] = cx + std::cos(a) * rx * k;
            ys[i] = cy + std::sin(a) * ry * k;
        }
        g.polygon(xs, ys, kPts, SDL_Color{0, 0, 0, 40});
    }
}

// A cube with the controller's X, Y and Z axes through it. Axes pointing away are drawn
// first, so the cube hides them; axes pointing toward the player go on top.
void drawCube(Gfx& g, SDL_FRect box, const Mat3& rot) {
    const float cx = box.x + box.w / 2, cy = box.y + box.h / 2, scale = box.h * 0.3f;
    static const char* const kNames[3] = {"X", "Y", "Z"};
    auto axis = [&](int i) {
        const AxisTip t = projectAxis(rot, i, cx, cy, scale);
        g.line(cx, cy, t.x, t.y, 5.f, kAxis[i]);
        g.circle(t.x, t.y, 14, theme::outline);  // dark rim, like the cube's edges
        g.circle(t.x, t.y, 12, kAxis[i]);
        g.text(kNames[i], t.x, t.y - 11, 20, theme::outline, Align::Center, true);
    };
    drawShadow(g, cx, cy + scale * 1.25f, scale * 0.95f, scale * 0.22f);
    for (int i = 0; i < 3; ++i) if (projectAxis(rot, i, cx, cy, scale).depth <= 0) axis(i);
    drawFigure(g, cubeModel(), box, rot, scale);
    for (int i = 0; i < 3; ++i) if (projectAxis(rot, i, cx, cy, scale).depth > 0) axis(i);
}

// One cube, or two side by side when a Nunchuk adds its own accelerometer.
void drawModel(Gfx& g, SDL_FRect box, const DeviceState& d) {
    widgets::well(g, box, 10);
    if (!d.snap.hasNunchukAccel) {
        drawCube(g, box, shownOrientation(d));
        return;
    }
    const SDL_FRect left{box.x, box.y + 36, box.w / 2, box.h - 36};
    const SDL_FRect right{box.x + box.w / 2, box.y + 36, box.w / 2, box.h - 36};
    drawCube(g, left, shownOrientation(d));
    drawCube(g, right, tiltFromGravity(d.snap.nunchukAccel));
    // Name over each cube, with "tilt only" under it when it can't see turns.
    auto caption = [&](const SDL_FRect& r, const char* name, bool tiltOnly) {
        g.text(name, r.x + r.w / 2, box.y + 6, 18, theme::text, Align::Center);
        if (tiltOnly) g.text(tr(S_TiltOnlyShort), r.x + r.w / 2, box.y + 24, 16, theme::textDim, Align::Center);
    };
    caption(left, "Wii Remote", !d.snap.hasOrient);
    caption(right, "Nunchuk", true);
}

void values(Gfx& g, float x, float y, float w, const char* title, const char* unit, Vec3 v, const char* format) {
    g.text(*unit ? fmt("%s (%s)", title, unit) : std::string(title), x, y, 20, theme::text, Align::Left, true);
    const float vals[3] = {v.x, v.y, v.z};
    const char* names[3] = {"X", "Y", "Z"};
    for (int i = 0; i < 3; ++i) g.text(fmt(format, names[i], vals[i]), x + i * w / 3, y + 28, 20, kAxis[i]);
}
}  // namespace

void drawMotionTab(const TabContext& c) {
    Gfx& g = c.g;
    const Snapshot& s = c.d.snap;
    SDL_FRect in = widgets::card(g, c.area, tr(S_TabMotion));

    drawModel(g, {in.x, in.y, in.w, 220}, c.d);

    float y = in.y + 236;
    if (s.hasGyro) values(g, in.x, y, in.w, tr(S_Gyro), "°/s", s.gyro, "%s %+7.1f");
    else g.text(tr(S_NeedsMotionPlus), in.x, y, 20, theme::textDim);
    y += 58;
    if (s.hasAccel) values(g, in.x, y, in.w, tr(S_Accel), "g", s.accel, "%s %+6.2f");
    y += 58;
    if (s.hasNunchukAccel) values(g, in.x, y, in.w, tr(S_NunchukAccel), "g", s.nunchukAccel, "%s %+6.2f");
    else if (s.hasMag) values(g, in.x, y, in.w, tr(S_Mag), "", s.mag, "%s %+6.2f");  // GamePad compass

    // Footer notes, bottom up. Recenter needs a real orientation; tilt-only
    // controllers always know which way is down.
    float bottom = in.y + in.h;
    auto note = [&](const char* text) {
        const int px = g.textWidth(text, 18) <= in.w ? 18 : 16;  // long translations
        g.text(text, in.x, bottom - 26, px, theme::textDim);
        bottom -= 26;
    };
    if (s.hasOrient) {
        if (widgets::touchButton(g, {in.x, bottom - 40, 210, 40}, tr(S_Recenter), theme::accent, c.tap))
            c.reg.recenter(c.device);
        bottom -= 46;
        note(tr(S_RecenterHint));
    } else {
        note(tr(S_TiltOnly));
    }
    if (s.hasNunchukAccel) note(tr(S_NunchukTiltOnly));
}
