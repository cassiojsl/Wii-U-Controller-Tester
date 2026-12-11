// Battery tab: battery level and rumble test.
#include "core/leds.hpp"
#include "core/rumble.hpp"
#include "core/stats.hpp"
#include "ui/format.hpp"
#include "core/i18n.hpp"
#include "ui/tabs.hpp"
#include "ui/theme.hpp"

void drawBatteryTab(const TabContext& c) {
    Gfx& g = c.g;
    const Snapshot& s = c.d.snap;
    SDL_FRect in = widgets::card(g, c.area, tr(S_BatteryRumble));

    // The console only reports a few steps: 0..4 (Wii Remote, Pro) or 0..5 (GamePad).
    widgets::battery(g, {in.x, in.y + 8, 150, 66}, s.battery, s.batteryMax, s.charging);
    const bool known = s.battery >= 0;
    const bool ok = known && s.battery * 2 >= s.batteryMax;
    g.text(s.charging ? tr(S_BatCharging) : batteryLabel(s.battery, s.batteryMax), in.x + 180, in.y + 12, 30,
           s.charging ? theme::accent : ok ? theme::good : known ? theme::bad : theme::textDim, Align::Left, true);
    g.text(s.charging ? std::string(tr(S_ChargingNoLevel)) : known ? fmt(tr(S_Level), s.battery, s.batteryMax) : std::string(tr(S_LevelNotRead)),
           in.x + 180, in.y + 50, 20, theme::textDim);

    // Rumble: three patterns; each stops by itself, tap the running one to stop early.
    float y = in.y + 130;
    g.text(tr(S_Rumble), in.x, y, 24, theme::text, Align::Left, true);
    const bool on = c.reg.rumbling(c.device);
    static const RumblePattern kPatterns[] = {RumblePattern::Short, RumblePattern::Long, RumblePattern::Pulse};
    static const Str kLabels[] = {S_RumbleShort, S_RumbleLong, S_RumblePulse};
    const float bw = (in.w - 2 * 12) / 3;
    for (int i = 0; i < 3; ++i) {
        const bool running = on && c.reg.rumblePattern(c.device) == kPatterns[i];
        if (widgets::touchButton(g, {in.x + i * (bw + 12), y + 40, bw, 52}, running ? tr(S_Stop) : tr(kLabels[i]),
                                 running ? theme::bad : theme::accent, c.tap))
            c.reg.setRumble(c.device, !running, c.now, kPatterns[i]);
    }
    if (on) {
        float left = (float)(c.d.rumbleStart + rumbleLength(c.reg.rumblePattern(c.device)) - c.now);
        g.text(fmt(tr(S_Rumbling), left > 0 ? left : 0.f), in.x, y + 104, 20, theme::accent);
    } else if (s.kind == DeviceKind::GamePad) {
        // The GamePad's own Vibration setting switches the motor off for every app.
        g.text(tr(S_RumbleOff1), in.x, y + 98, 18, theme::textDim);
        g.text(tr(S_RumbleOff2), in.x, y + 120, 18, theme::textDim);
    } else {
        g.text(tr(S_RumbleHint), in.x, y + 108, 18, theme::textDim);
    }

    // GamePad: its only switchable lights are the infrared LEDs of the sensor bar.
    if (s.kind == DeviceKind::GamePad) {
        // Two compact sections below the rumble test.
        y += 152;
        LedState& leds = c.leds;
        g.text(tr(S_SensorBar), in.x, y, 22, theme::text, Align::Left, true);
        if (widgets::touchButton(g, {in.x, y + 32, 220, 44}, leds.sensorBar ? tr(S_On) : tr(S_Off),
                                 leds.sensorBar ? theme::accent : theme::cardHi, c.tap, leds.sensorBar ? theme::bg : theme::text))
            leds.sensorBar = !leds.sensorBar;
        g.text(tr(S_SensorBarIrHint), in.x, y + 84, 18, theme::textDim);

        // HOME button LED: the pattern numbers are undocumented, so offer a few to try.
        y += 112;
        g.text(tr(S_HomeLed), in.x, y, 22, theme::text, Align::Left, true);
        // Patterns 0 and 3 did nothing useful on hardware; offer the two that light it.
        static const int kPatterns[] = {1, 2};
        for (int i = 0; i < 2; ++i) {
            const bool on = leds.homeLed == kPatterns[i];
            const char label[2] = {(char)('1' + i), 0};
            if (widgets::touchButton(g, {in.x + i * 76.f, y + 32, 64, 44}, label, on ? theme::accent : theme::cardHi, c.tap,
                                     on ? theme::bg : theme::text))
                leds.homeLed = on ? -1 : kPatterns[i];  // tap again to turn it off
        }
        g.text(tr(S_HomeLedHint), in.x, y + 84, 18, theme::textDim);
        return;  // no room for the battery tips below
    }

    // LEDs: start from the player LED the console shows, tap to toggle each one.
    if (hasLeds(s.kind)) {
        LedState& leds = c.leds;
        if (leds.device != c.device) {
            leds.device = c.device;
            leds.mask = playerLed(ledChannel(c.device));
        }
        y += 170;
        g.text(tr(S_Leds), in.x, y, 24, theme::text, Align::Left, true);
        for (int i = 0; i < 4; ++i) {
            const bool on = leds.mask & (1u << i);
            const char label[2] = {(char)('1' + i), 0};
            if (widgets::touchButton(g, {in.x + i * 76.f, y + 40, 64, 52}, label, on ? theme::accent : theme::cardHi, c.tap,
                                     on ? theme::bg : theme::text))
                leds.mask ^= (uint8_t)(1u << i);
        }
        g.text(tr(S_LedHint), in.x, y + 108, 18, theme::textDim);
    }

    g.text(tr(S_BatteryTip1), in.x, in.y + in.h - 52, 18, theme::textDim);
    g.text(tr(S_BatteryTip2), in.x, in.y + in.h - 28, 18, theme::textDim);
}
