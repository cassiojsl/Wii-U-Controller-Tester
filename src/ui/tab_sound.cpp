// Sound tab: GamePad speakers plus the GamePad microphone, or the Wii Remote speaker.
#include <cmath>
#include "core/i18n.hpp"
#include "core/leds.hpp"
#include "ui/format.hpp"
#include "ui/tabs.hpp"
#include "ui/theme.hpp"

namespace {
// Row of option buttons; the selected one is lit. Returns the tapped index or -1.
int options(Gfx& g, float x, float y, float w, const char* const* labels, int count, int selected, const Tap& tap) {
    const float gap = 2 * theme::kPx, bw = (w - gap * (count - 1)) / count;
    int tapped = -1;
    for (int i = 0; i < count; ++i) {
        const bool sel = i == selected;
        if (widgets::touchButton(g, {x + i * (bw + gap), y, bw, 40}, labels[i], sel ? theme::accent : theme::cardHi, tap,
                                 sel ? theme::bg : theme::text))
            tapped = i;
    }
    return tapped;
}

void drawRemoteSpeaker(const TabContext& c, SDL_FRect in) {
    Gfx& g = c.g;
    SoundState& s = c.sound;
    g.text(tr(S_RemoteSpeaker), in.x, in.y, 22, theme::text, Align::Left, true);
    if (widgets::touchButton(g, {in.x, in.y + 44, 220, 52}, s.remoteTesting ? tr(S_Stop) : tr(S_Play),
                             s.remoteTesting ? theme::bad : theme::good, c.tap))
        s.remoteTesting = !s.remoteTesting;
    g.text(tr(S_RemoteHint1), in.x, in.y + 120, 18, theme::textDim);
    g.text(tr(S_RemoteHint2), in.x, in.y + 144, 18, theme::textDim);
}

// GamePad volume slider and headphone jack.
void drawVolume(const TabContext& c, float x, float y, float w) {
    Gfx& g = c.g;
    const Snapshot& s = c.d.snap;
    const float labelW = 210, valueW = 56;
    g.text(tr(S_Volume), x, y, 20, theme::text, Align::Left, true);
    const int v = s.volume < 0 ? 0 : s.volume;
    widgets::barH(g, {x + labelW, y + 4, w - labelW - valueW, 16}, v / 255.f, false, theme::accent);
    g.text(fmt("%d", v), x + w, y, 20, theme::text, Align::Right);
    // Headphones on the left, the slider range seen on the right.
    g.text(fmt("%s: %s", tr(S_Headphones), tr(s.headphones == 1 ? S_Plugged : S_NotPlugged)), x, y + 28, 18,
           s.headphones == 1 ? theme::good : theme::textDim);
    if (c.d.volMin >= 0)  // slide end to end: should cover the whole range
        g.text(fmt(tr(S_VolRange), c.d.volMin, c.d.volMax), x + w, y + 28, 18, theme::textDim, Align::Right);
}

// Microphone meter: live loudness with a peak mark, in dB of full scale.
void drawMic(const TabContext& c, float x, float y, float w) {
    Gfx& g = c.g;
    const SoundState& s = c.sound;
    g.text(tr(S_Mic), x, y, 22, theme::text, Align::Left, true);
    if (!s.micOk) {
        g.text(tr(S_MicOff), x, y + 36, 20, theme::textDim);
        return;
    }
    const float barW = w - 110;
    const SDL_Color color = s.micMeter > 0.9f ? theme::bad : s.micMeter > 0.7f ? theme::warn : theme::good;
    widgets::barH(g, {x, y + 40, barW, 18}, s.micMeter, false, color);
    const float px = x + barW * s.micPeak;
    g.fillRect({px - 1.5f, y + 36, 3, 26}, theme::text);
    const int db = (int)std::lround(s.micMeter * 60 - 60);
    g.text(s.micMeter > 0 ? fmt("%d dB", db) : std::string("-60 dB"), x + w, y + 36, 20, theme::text, Align::Right);
    g.text(tr(S_MicHint), x, y + 72, 18, theme::textDim);
}
}  // namespace

void drawSoundTab(const TabContext& c) {
    Gfx& g = c.g;
    SoundState& s = c.sound;
    SDL_FRect in = widgets::card(g, c.area, tr(S_TabSound));
    if (s.musicOn) g.text(tr(S_MusicPaused), in.x, in.y + in.h - 24, 18, theme::accent2);
    if (hasRemoteSpeaker(c.d.snap.kind)) {
        drawRemoteSpeaker(c, in);
        return;
    }
    g.text(tr(S_SpeakerTest), in.x, in.y, 22, theme::text, Align::Left, true);

    const float labelW = 120, x = in.x + labelW, w = in.w - labelW;
    float y = in.y + 40;
    int t;

    g.text(tr(S_Side), in.x, y + 10, 20, theme::textDim);
    // Shown left to right: Left, Both, Right.
    const char* sides[] = {tr(S_StickLeft), tr(S_Both), tr(S_StickRight)};
    const SoundSide sideAt[] = {SoundSide::Left, SoundSide::Both, SoundSide::Right};
    int sideSel = 0;
    for (int i = 0; i < 3; ++i) if (sideAt[i] == s.side) sideSel = i;
    if ((t = options(g, x, y, w, sides, 3, sideSel, c.tap)) >= 0) s.side = sideAt[t];

    y += 56;
    g.text(tr(S_Tone), in.x, y + 10, 20, theme::textDim);
    const char* tones[] = {tr(S_Beep), tr(S_Sweep)};
    if ((t = options(g, x, y, w, tones, 2, (int)s.tone, c.tap)) >= 0) s.tone = (Tone)t;

    // Play / Stop. A change of side or sound applies right away.
    y += 72;
    if (widgets::touchButton(g, {in.x, y, 220, 52}, s.testing ? tr(S_Stop) : tr(S_Play),
                             s.testing ? theme::bad : theme::good, c.tap))
        s.testing = !s.testing;

    y += 64;
    g.text(tr(S_SoundHint1), in.x, y, 18, theme::textDim);

    drawVolume(c, in.x, y + 32, in.w);
    drawMic(c, in.x, y + 88, in.w);
}
