// Sticks tab: stick position, range, max radius and drift; analog triggers.
#include <cmath>
#include "core/hotspots.hpp"
#include "ui/format.hpp"
#include "core/i18n.hpp"
#include "ui/tabs.hpp"
#include "ui/theme.hpp"

namespace {
// Drift = how far the stick rests from the center. Lower is better.
SDL_Color driftColor(float drift) {
    return drift < 0.05f ? theme::good : drift < 0.10f ? theme::warn : theme::bad;
}

// Roundness: shortest / longest reach around the gate. A stock octagonal gate is about 92%.
std::string roundnessText(const StickStats& st) {
    const float r = st.gateRoundness();
    if (r < 0) return fmt("%d/%d", st.gateFilled(), StickStats::kGateBins);  // still tracing
    return fmt("%d%%", (int)std::lround(r * 100));
}

SDL_Color roundnessColor(const StickStats& st) {
    const float r = st.gateRoundness();
    if (r < 0) return theme::textDim;
    return r >= 0.88f ? theme::good : r >= 0.80f ? theme::warn : theme::bad;
}

void stickColumn(Gfx& g, float x, float y, float w, const char* title, Vec2 pos, const StickStats& st) {
    g.text(title, x + w / 2, y, 22, theme::text, Align::Center, true);
    const float dial = std::min(w, 186.f);
    widgets::stickDial(g, {x + (w - dial) / 2, y + 32, dial, dial}, pos, st);

    Vec2 rest = st.restEstimate();
    float drift = std::hypot(rest.x, rest.y);
    float ry = y + 32 + dial + 14;
    widgets::valueRow(g, x, ry, w, "X", fmt("%+.3f", pos.x), theme::text);
    widgets::valueRow(g, x, ry + 26, w, "Y", fmt("%+.3f", pos.y), theme::text);
    widgets::valueRow(g, x, ry + 52, w, tr(S_MaxRadius), fmt("%.2f", st.maxRadius()), st.maxRadius() > 0.95f ? theme::good : theme::text);
    widgets::valueRow(g, x, ry + 78, w, tr(S_Drift), fmt("%.3f", drift), driftColor(drift));
    widgets::valueRow(g, x, ry + 104, w, tr(S_RangeX), st.x.empty() ? "-" : fmt("%+.2f %+.2f", st.x.min, st.x.max), theme::textDim);
    widgets::valueRow(g, x, ry + 130, w, tr(S_RangeY), st.y.empty() ? "-" : fmt("%+.2f %+.2f", st.y.min, st.y.max), theme::textDim);
    widgets::valueRow(g, x, ry + 156, w, tr(S_Roundness), roundnessText(st), roundnessColor(st));
}
}  // namespace

void drawSticksTab(const TabContext& c) {
    Gfx& g = c.g;
    const Snapshot& s = c.d.snap;
    SDL_FRect in = widgets::card(g, c.area, tr(S_TabSticks));

    const bool hasL = stickCenterL(s.kind).x >= 0, hasR = stickCenterR(s.kind).x >= 0;
    if (!hasL && !hasR) {
        g.text(tr(S_NoSticks), in.x, in.y + 10, 22, theme::textDim);
        return;
    }

    const float gap = 24;
    if (hasL && hasR) {
        const float w = (in.w - gap) / 2;
        const bool gc = s.kind == DeviceKind::GameCube;
        stickColumn(g, in.x, in.y, w, tr(gc ? S_MainStick : S_StickLeft), s.stickL, c.d.stickL);
        stickColumn(g, in.x + w + gap, in.y, w, tr(gc ? S_CStick : S_StickRight), s.stickR, c.d.stickR);
    } else {
        stickColumn(g, in.x + in.w / 4, in.y, in.w / 2, tr(S_Stick), s.stickL, c.d.stickL);
    }

    // Analog triggers (original Classic, GameCube): how far each is pulled, and where its click
    // fires at the end of the travel. The GameCube value is shown 0..255 as sent, so a trigger
    // that never reaches the end (or never rests at 0) is easy to spot. The Classic Pro has
    // digital L and R: nothing to show.
    float y = in.y + in.h - 92;
    const bool triggers = analogTriggers(s.kind, c.classic);
    if (!triggers) g.text(tr(S_GateHint), in.x, in.y + in.h - 70, 18, theme::textDim);  // the trigger bars use this space
    if (triggers) {
        const bool gc = s.kind == DeviceKind::GameCube;
        const float pull[2] = {s.triggerL, s.triggerR};
        const TriggerStats* stats[2] = {&c.d.triggerL, &c.d.triggerR};
        const uint32_t clickBtn[2] = {BtnL, BtnR};
        const auto show = [gc](float v) { return gc ? fmt("%d", (int)std::lround(v * 255)) : fmt("%.2f", v); };
        constexpr float kClickW = 170;
        for (int i = 0; i < 2; ++i) {
            const float ry = y + 26 * i;
            g.text(fmt("%s %s", i == 0 ? "L" : "R", show(pull[i]).c_str()), in.x, ry, 20, theme::text);
            const SDL_FRect bar{in.x + 90, ry + 6, in.w - 90 - kClickW, 12};
            widgets::barH(g, bar, pull[i], false, theme::accent);
            const float at = stats[i]->clickAt;
            if (at >= 0) g.fillRect({bar.x + bar.w * at - 1.5f, bar.y - 3, 3, bar.h + 6}, theme::warn);  // where it clicked

            // Click lamp: lit while the click is held, then the pull where it last fired.
            const float lx = in.x + in.w - kClickW + 16;
            g.fillRect({lx, ry + 4, 14, 14}, (s.buttons & clickBtn[i]) ? theme::good : theme::textDim);
            g.text(at >= 0 ? fmt("%s %s", tr(S_Click), show(at).c_str()) : std::string(tr(S_Click)), lx + 22, ry, 18, theme::text);
        }
    }

    if (widgets::touchButton(g, {in.x, in.y + in.h - 40, 150, 40}, tr(S_Reset), theme::warn, c.tap)) c.reg.resetStats(c.device);
    g.text(tr(S_RestHint), in.x + in.w, in.y + in.h - 30, 18, theme::textDim, Align::Right);
}
