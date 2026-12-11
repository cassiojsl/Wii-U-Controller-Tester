#include "ui/app.hpp"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>
#include "core/hotspots.hpp"
#include "core/i18n.hpp"
#include "core/names.hpp"
#include "core/nav.hpp"
#include "ui/tabs.hpp"
#include "ui/theme.hpp"

namespace {
constexpr float P = theme::kPx;
constexpr SDL_FRect kControllerRect{16, 116, 760, 576};  // inner 724x540: fits art (240x176) at 3x
constexpr SDL_FRect kTabRect{788, 116, 476, 576};

// Short names for the header chips.
const char* shortName(DeviceKind k) {
    switch (k) {
        case DeviceKind::GamePad: return "GamePad";
        case DeviceKind::ProController: return "Pro";
        case DeviceKind::WiiRemote: return "Wii Remote";
        case DeviceKind::WiiRemotePlus: return "Remote Plus";
        case DeviceKind::WiiRemoteNunchuk: return "Nunchuk";
        case DeviceKind::WiiRemoteClassic: return "Classic";
        case DeviceKind::GameCube: return "GameCube";
        default: return "?";
    }
}

SDL_Color withAlpha(SDL_Color c, Uint8 a) { c.a = a; return c; }
}  // namespace

void App::frame(Gfx& g, Registry& reg, const Tap& tap, double now) {
    g.beginFrame();
    if (screen_.active()) { drawScreenTest(g, tap, now); return; }  // takes the whole screen
    widgets::setClock(now);
    SDL_SetRenderDrawColor(g.renderer(), theme::bg.r, theme::bg.g, theme::bg.b, 255);
    SDL_RenderClear(g.renderer());
    drawBackground(g);

    drawHeader(g, reg, tap);

    const int dev = reg.selectedIndex();
    const DeviceState& d = reg.device(dev);
    // Tabs follow the controller on screen; a tab it doesn't have falls back to Buttons.
    kind_ = (d.snap.connected || d.everSeen) ? d.snap.kind : DeviceKind::Unknown;
    if (!tabAvailable(tab_, kind_)) selectTab(tabFor(tab_, kind_), now);
    if (!tabAvailable(prevTab_, kind_)) prevTab_ = tab_;
    drawTabBar(g, tap, now);
    if (dev != lastDevice_) {
        if (lastDevice_ >= 0) deviceAnim_.start(now);  // no animation on the very first frame
        lastDevice_ = dev;
    }
    if (!d.snap.connected && !d.everSeen) {
        SDL_FRect in = widgets::panel(g, {16, 116, 1248, 576});
        g.text(tr(S_NoController), in.x + in.w / 2, in.y + in.h / 2 - 40, 36, theme::text, Align::Center, true);
        g.text(tr(S_NoControllerHint), in.x + in.w / 2, in.y + in.h / 2 + 10, 22, theme::textDim, Align::Center);
        return;
    }

    // New controller on screen: it rises into place and fades in.
    const float de = easeOut(deviceAnim_.progress(now));
    g.setOffset(0, (1 - de) * 18);
    drawController(g, d, kControllerRect, tap);
    g.setOffset(0, 0);
    if (de < 1) g.fillRect(kControllerRect, withAlpha(theme::bg, (Uint8)((1 - de) * 220)));

    // New tab: its panel slides in from the right and fades in.
    const float te = easeOut(tabAnim_.progress(now));
    g.setOffset((1 - te) * 36, 0);
    TabContext c{g, reg, dev, d, kTabRect, tap, now, sound_, leds_, camera_, padInfo_, screen_, classic_};
    switch (tab_) {
        case TabButtons: drawButtonsTab(c); break;
        case TabSticks: drawSticksTab(c); break;
        case TabMotion: drawMotionTab(c); break;
        case TabPointer: drawPointerTab(c); break;
        case TabBatteryRumble: drawBatteryTab(c); break;
        case TabSound: drawSoundTab(c); break;
        case TabCamera: drawCameraTab(c); break;
        case TabStats: drawStatsTab(c); break;
    }
    g.setOffset(0, 0);
    if (te < 1) g.fillRect(kTabRect, withAlpha(theme::bg, (Uint8)((1 - te) * 200)));

    // The controller on screen dropped out: keep its last data, say so clearly.
    if (!d.snap.connected) {
        const SDL_FRect r = kControllerRect;
        g.fillRect(r, withAlpha(theme::bg, 200));
        g.text(tr(S_Disconnected), r.x + r.w / 2, r.y + r.h / 2 - 30, 36, theme::bad, Align::Center, true);
        g.text(tr(S_DisconnectedHint), r.x + r.w / 2, r.y + r.h / 2 + 16, 20, theme::textDim, Align::Center);
    }

    drawFooter(g);
    drawShortcutHints(g);
}

namespace {
// Small pictures of the buttons used in the footer.
enum class Icon { B, Dpad, Home, Start };

float iconWidth(Icon i) { return i == Icon::Start ? 50.f : i == Icon::Dpad ? 22.f : 22.f; }

void drawIcon(Gfx& g, Icon icon, float x, float cy) {
    switch (icon) {
        case Icon::B:
            g.circle(x + 11, cy, 11, theme::outline);
            g.circle(x + 11, cy, 9.5f, theme::cardHi);
            g.text("B", x + 11, cy - 8, 14, theme::text, Align::Center, true);
            break;
        case Icon::Dpad: {  // left and right arms lit: they change the tab
            g.roundRect({x + 7, cy - 11, 8, 22}, 2, theme::cardHi);
            g.roundRect({x, cy - 4, 22, 8}, 2, theme::cardHi);
            g.roundRect({x, cy - 4, 7, 8}, 2, theme::accent);
            g.roundRect({x + 15, cy - 4, 7, 8}, 2, theme::accent);
            break;
        }
        case Icon::Home: {  // a little house in a circle
            g.circle(x + 11, cy, 11, theme::outline);
            g.circle(x + 11, cy, 9.5f, theme::cardHi);
            const float xs[3] = {x + 5, x + 11, x + 17}, ys[3] = {cy, cy - 6, cy};
            g.polygon(xs, ys, 3, theme::text);
            g.fillRect({x + 7, cy, 8, 5}, theme::text);
            break;
        }
        case Icon::Start:
            g.roundRect({x, cy - 9, 50, 18}, 9, theme::outline);
            g.roundRect({x + 1.5f, cy - 7.5f, 47, 15}, 7.5f, theme::cardHi);
            g.text("START", x + 25, cy - 6, 11, theme::text, Align::Center, true);
            break;
    }
}
}  // namespace

// Bottom line: the controller shortcuts, as button pictures and a few words.
void App::drawFooter(Gfx& g) {
    struct Item { bool isIcon; Icon icon; const char* text; };
    const bool gc = kind_ == DeviceKind::GameCube;
    std::vector<Item> items = {{true, Icon::B, nullptr}, {false, Icon::B, "+"}, {true, Icon::Dpad, nullptr},
                               {false, Icon::B, tr(S_FtChangeTab)}, {false, Icon::B, "   "}};
    if (gc || !systemHomeMenu(tab_)) {
        // HOME is under test here (GameCube: START always): hold it to exit.
        items.push_back({false, Icon::B, tr(S_FtHold)});
        items.push_back({true, gc ? Icon::Start : Icon::Home, nullptr});
        items.push_back({false, Icon::B, tr(S_FtExit)});
    } else {
        items.push_back({true, Icon::Home, nullptr});
        items.push_back({false, Icon::B, tr(S_FtHomeMenu)});
    }
    constexpr int kPx = 16;
    constexpr float kGap = 6, kCy = 704;
    float total = 0;
    for (const Item& it : items) total += (it.isIcon ? iconWidth(it.icon) : g.textWidth(it.text, kPx)) + kGap;
    float x = 640 - (total - kGap) / 2;
    for (const Item& it : items) {
        if (it.isIcon) {
            drawIcon(g, it.icon, x, kCy);
            x += iconWidth(it.icon) + kGap;
        } else {
            g.text(it.text, x, kCy - 8, kPx, theme::textDim);
            x += g.textWidth(it.text, kPx) + kGap;
        }
    }
}

// Pop-ups for the controller shortcuts: the tab hint and the HOME hold bar.
void App::drawShortcutHints(Gfx& g) {
    if (combo_) {
        const char* hint = tr(S_ComboHint);
        const float w = g.textWidth(hint, 20) + 16 * P;
        const SDL_FRect rc{640 - w / 2, 112, w, 14 * P};
        widgets::surface(g, rc, rc.h / 2, theme::cardHi);
        g.text(hint, 640, rc.y + 10, 20, theme::text, Align::Center);
    }
    if (exitProgress_ > 0) {
        g.fillRect({0, 0, (float)theme::kScreenW, (float)theme::kScreenH}, withAlpha(theme::bg, 150));
        const SDL_FRect rc{440, 300, 400, 120};
        widgets::surface(g, rc, 16, theme::cardHi);
        g.text(tr(S_HoldHomeExit), 640, rc.y + 24, 22, theme::text, Align::Center, true);
        widgets::barH(g, {rc.x + 32, rc.y + 72, rc.w - 64, 18}, exitProgress_, false, theme::accent2);
    }
}

// Faint grid behind everything, like the backdrop of the controller art.
void App::drawBackground(Gfx& g) {
    constexpr float kCell = 36;
    for (float x = kCell - 1; x < theme::kScreenW; x += kCell) g.fillRect({x, 0, 2, (float)theme::kScreenH}, theme::grid);
    for (float y = kCell - 1; y < theme::kScreenH; y += kCell) g.fillRect({0, y, (float)theme::kScreenW, 2}, theme::grid);
}

namespace {
// Small D-pad: a plus sign made of two bars.
void dpadMark(Gfx& g, float cx, float cy, float size, SDL_Color c) {
    const float arm = size * 0.34f;
    g.roundRect({cx - size / 2, cy - arm / 2, size, arm}, 2, c);
    g.roundRect({cx - arm / 2, cy - size / 2, arm, size}, 2, c);
}

// Four face buttons in a diamond.
void faceButtonsMark(Gfx& g, float cx, float cy, float size, SDL_Color c) {
    const float d = size * 0.34f, r = size * 0.17f;
    g.circle(cx, cy - d, r, c);
    g.circle(cx, cy + d, r, c);
    g.circle(cx - d, cy, r, c);
    g.circle(cx + d, cy, r, c);
}
}  // namespace

// Logo: one dark rounded badge (the tab color) behind the whole name, with a white D-pad
// and face buttons at the ends. "U" is cyan, the rest white.
// Returns the x where the logo ends.
float App::drawLogo(Gfx& g, float x, float y) {
    constexpr int kPx = 30;
    const std::pair<const char*, SDL_Color> words[] = {
        {"Wii ", theme::text}, {"U ", theme::accent}, {"Controller ", theme::text}, {"Tester", theme::text}};
    float textW = 0;
    for (const auto& w : words) textW += g.textWidth(w.first, kPx, true);
    const float mark = 16, pad = 11, gap = 10, h = 44;
    const float w = pad + mark + gap + textW + gap + mark + pad;

    widgets::surface(g, {x, y, w, h}, 13, theme::card);
    dpadMark(g, x + pad + mark / 2, y + h / 2, mark, theme::text);
    faceButtonsMark(g, x + w - pad - mark / 2, y + h / 2, mark, theme::text);
    float tx = x + pad + mark + gap;
    for (const auto& word : words) {
        g.text(word.first, tx, y + 2, kPx, word.second, Align::Left, true);  // letters centered on the marks
        tx += g.textWidth(word.first, kPx, true);
    }
    return x + w;
}

// Pixel-art speaker for the music button: sound waves when on, a cross when off.
void drawSpeaker(Gfx& g, float x, float cy, bool on, SDL_Color color) {
    static const char* const kOn[] = {"...#.....#.", "..##..#...#", "####...#..#", "####...#..#",
                                      "####...#..#", "..##..#...#", "...#.....#."};
    static const char* const kOff[] = {"...#.......", "..##..#...#", "####...#.#.", "####....#..",
                                       "####...#.#.", "..##..#...#", "...#......."};
    constexpr float kCell = 2;
    const char* const* rows = on ? kOn : kOff;
    for (int r = 0; r < 7; ++r)
        for (int c = 0; rows[r][c]; ++c)
            if (rows[r][c] == '#') g.fillRect({x + c * kCell, cy - 7 + r * kCell, kCell, kCell}, color);
}
constexpr float kSpeakerW = 22;

void App::drawHeader(Gfx& g, Registry& reg, const Tap& tap) {
    const float titleEnd = drawLogo(g, 10, 8);

    // Music on/off, next to the title.
    {
        const std::string label = std::string(tr(S_Music)) + " " + tr(sound_.musicOn ? S_On : S_Off);
        const float textW = g.textWidth(label, 18);
        const float w = textW + 8 + kSpeakerW + 10 * P;
        SDL_FRect rc{titleEnd + 6 * P, 14, w, 12 * P};
        const SDL_Color ink = sound_.musicOn ? theme::bg : theme::textDim;
        widgets::surface(g, rc, rc.h / 2, sound_.musicOn ? theme::accent : theme::cardHi);
        g.text(label, rc.x + 5 * P, rc.y + 7, 18, ink);
        drawSpeaker(g, rc.x + 5 * P + textW + 8, rc.y + rc.h / 2, sound_.musicOn, ink);
        if (tap.down && hit({rc.x, rc.y, rc.w, rc.h}, tap.x, tap.y)) sound_.musicOn = !sound_.musicOn;
    }

    // Connected controllers, right-aligned. Tap one to show it.
    float x = 1264;
    for (int i = kRegistryDevices - 1; i >= 0; --i) {
        const DeviceState& d = reg.device(i);
        if (!d.snap.connected) continue;
        const bool sel = i == reg.selectedIndex();
        std::string label = sel ? kindName(d.snap.kind) : shortName(d.snap.kind);  // full name when shown
        float w = g.textWidth(label, 18) + 10 * P;
        x -= w;
        SDL_FRect rc{x, 14, w, 12 * P};
        widgets::surface(g, rc, rc.h / 2, sel ? theme::accent : theme::cardHi);
        g.text(label, rc.x + 5 * P, rc.y + 7, 18, sel ? theme::bg : theme::text);
        if (tap.down && hit({rc.x, rc.y, rc.w, rc.h}, tap.x, tap.y)) reg.select(i);
        x -= 2 * P;
    }
}

void App::selectTab(int t, double now) {
    if (t == tab_ || !tabAvailable(t, kind_)) return;
    widgets::noteClick();
    prevTab_ = tab_;  // the highlight starts from where it is now, even mid-slide
    tab_ = t;
    tabAnim_.start(now);
    sound_.testing = false;  // leaving the Sound tab stops the test sounds
    sound_.remoteTesting = false;
}

void App::stepTab(int dir, double now) { selectTab(::stepTab(tab_, dir, kind_), now); }

void App::drawTabBar(Gfx& g, const Tap& tap, double now) {
    if (tap.down) {
        const int t = tabAt(tap.x, tap.y, kind_);
        if (t >= 0) selectTab(t, now);
    }
    for (int i = 0; i < kTabCount; ++i) {
        SDL_FRectLite r = tabRect(i, kind_);
        if (r.w <= 0) continue;
        widgets::surface(g, {r.x, r.y, r.w, r.h}, 3 * P, theme::card);
    }

    // The highlight slides from the old tab to the new one.
    const float e = easeOut(tabAnim_.progress(now));
    const SDL_FRectLite a = tabRect(prevTab_, kind_), b = tabRect(tab_, kind_);
    const SDL_FRect hl{lerp(a.x, b.x, e), b.y, lerp(a.w, b.w, e), b.h};
    widgets::surface(g, hl, 3 * P, theme::accent, false);

    for (int i = 0; i < kTabCount; ++i) {
        SDL_FRectLite r = tabRect(i, kind_);
        if (r.w <= 0) continue;
        const bool sel = i == tab_;
        // The label turns dark once the highlight is under it.
        const bool lit = sel ? e > 0.5f : (i == prevTab_ && e <= 0.5f);
        // Long names drop the bold, then shrink, so they always fit their tab.
        const float room = r.w - 4 * P;
        const bool bold = sel && g.textWidth(tabName(i), 20, true) <= room;
        int px = 20;
        while (px > 14 && g.textWidth(tabName(i), px, bold) > room) --px;
        g.text(tabName(i), r.x + r.w / 2, r.y + 8 + (20 - px) / 2, px, lit ? theme::bg : theme::textDim, Align::Center, bold);
    }
}

void App::drawController(Gfx& g, const DeviceState& d, SDL_FRect rect, const Tap& tap) {
    SDL_FRect in = widgets::panel(g, rect, theme::panel);
    const Snapshot& s = d.snap;
    const ArtSpec* art = artFor(s.kind, classic_);

    if (!art) return;

    // Largest whole-number zoom that fits, so every art pixel stays square.
    SDL_Texture* tex = g.image(art->file);
    int iw = 0, ih = 0;
    if (tex) SDL_QueryTexture(tex, nullptr, nullptr, &iw, &ih);
    if (iw == 0 || ih == 0) {
        g.text(tr(S_ImageMissing), in.x + in.w / 2, in.y + in.h / 2, 22, theme::bad, Align::Center);
        return;
    }
    const float zoom = std::max(1.f, std::floor(std::min(in.w / iw, in.h / ih)));
    const float w = iw * zoom, h = ih * zoom;
    const SDL_FRect img{std::round(in.x + (in.w - w) / 2), std::round(in.y + (in.h - h) / 2), w, h};
    g.drawImage(tex, img);

    const SDL_Color idleLabel = art->light ? SDL_Color{70, 76, 96, 255} : SDL_Color{201, 210, 234, 255};

    // Light up pressed buttons; analog triggers glow by how far they are pulled.
    for (int i = 0; i < art->spotCount; ++i) {
        const Hotspot& hs = art->spots[i];
        const float cx = img.x + hs.cx * w, cy = img.y + hs.cy * h, bw = hs.w * w, bh = hs.h * h;
        float level = (s.buttons & hs.btn) ? 1.f : 0.f;
        if (hs.btn == BtnL) level = std::max(level, s.triggerL);  // Classic and GameCube analog triggers
        if (hs.btn == BtnR) level = std::max(level, s.triggerR);

        if (level > 0.02f) {
            const SDL_FRect box{cx - bw / 2 - P, cy - bh / 2 - P, bw + 2 * P, bh + 2 * P};
            if (art->handDrawn) {
                // See-through glow with a solid edge, so the drawing's own letter shows.
                const SDL_Color fill = withAlpha(theme::accent, (Uint8)(60 + 70 * level));
                const SDL_Color edge = withAlpha(theme::accent, (Uint8)(120 + 135 * level));
                if (hs.shape == Hotspot::Circle) {
                    g.circle(cx, cy, bw / 2 + P, fill);
                    g.ring(cx, cy, bw / 2 + P, 3, edge);
                } else {
                    g.roundRect(box, 3 * P, fill);
                    g.roundRing(box, 3 * P, 3, edge);
                }
            } else {
                const SDL_Color c = withAlpha(theme::accent, (Uint8)(80 + 175 * level));
                if (hs.shape == Hotspot::Circle) g.circle(cx, cy, bw / 2 + P, c);
                else g.roundRect(box, 3 * P, c);
            }
        }
        // Generated pixel art has no letters, so they are written on top.
        if (hs.label[0] && !art->handDrawn) {
            // 20 px and up keep the pixel font sharp; smaller letters break up.
            int px = std::clamp((int)(std::min(bw, bh) * 0.8f), 20, 30);
            g.text(hs.label, cx, cy - px * 0.6f, px, level > 0.5f ? theme::bg : idleLabel, Align::Center, true);
        }
    }

    // Sticks: a cyan cap that follows the real stick.
    const Vec2 centers[2] = {art->stickL, art->stickR};
    const Vec2 values[2] = {s.stickL, s.stickR};
    const float travel = art->stickRadius * w;
    for (int k = 0; k < 2; ++k) {
        if (centers[k].x < 0) continue;
        const float bx = img.x + centers[k].x * w, by = img.y + centers[k].y * h;
        const float px = bx + values[k].x * travel, py = by - values[k].y * travel;
        g.circle(px, py, travel * 0.7f, theme::accentSoft);
        g.ring(px, py, travel * 0.7f, P, theme::accent);
        g.circle(px, py, 2 * P, theme::text);
    }

    // The two Classic models look different but report the same: the player says which one it is.
    if (s.kind == DeviceKind::WiiRemoteClassic) {
        const char* label = tr(classic_ == ClassicModel::Original ? S_ModelOriginal : S_ModelPro);
        const float bw = g.textWidth(label, 22, true) + 32;  // as wide as the button text needs
        if (widgets::touchButton(g, {in.x + 10, in.y + in.h - 54, bw, 44}, label, theme::accent2, tap))
            classic_ = classic_ == ClassicModel::Pro ? ClassicModel::Original : ClassicModel::Pro;
    }
}

// Screen test: one solid color (or the rainbow) on the whole screen.
// The hint shows for the first two seconds of each color, then gets out of the way.
void App::drawScreenTest(Gfx& g, const Tap& tap, double now) {
    if (screen_.step() != screenStep_) { screenStep_ = screen_.step(); screenSince_ = now; }
    const ScreenRgb c = screenColor(screen_.step(), now - screenSince_);
    SDL_SetRenderDrawColor(g.renderer(), c.r, c.g, c.b, 255);
    SDL_RenderClear(g.renderer());
    if (now - screenSince_ < 2.0) {
        const char* hint = tr(S_ScreenNext);
        const float w = (float)g.textWidth(hint, 22) + 48;
        g.roundRect({640 - w / 2, 640, w, 44}, 10, withAlpha(theme::bg, 220));
        g.text(hint, 640, 650, 22, theme::text, Align::Center, true);
    }
    if (tap.down) screen_.next();  // a tap anywhere moves on
}
