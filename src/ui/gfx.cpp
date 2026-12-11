#include "ui/gfx.hpp"

#include <SDL2/SDL_image.h>
#include <algorithm>
#include <cmath>
#include <vector>
#include "core/i18n.hpp"
#include "ui/theme.hpp"

namespace {

SDL_Vertex vert(SDL_FPoint p, SDL_Color c) { return SDL_Vertex{p, c, {0, 0}}; }

// Reads one UTF-8 character and moves `i` past it. Bad bytes become '?'.
uint32_t nextCodepoint(const std::string& s, size_t& i) {
    const unsigned char c = s[i++];
    int extra = c < 0x80 ? 0 : (c >> 5) == 6 ? 1 : (c >> 4) == 14 ? 2 : (c >> 3) == 30 ? 3 : -1;
    if (extra < 0) return '?';
    uint32_t cp = extra == 0 ? c : c & (0x3F >> extra);
    for (int k = 0; k < extra; ++k) {
        if (i >= s.size() || (s[i] & 0xC0) != 0x80) return '?';
        cp = (cp << 6) | (s[i++] & 0x3F);
    }
    return cp;
}
}  // namespace

bool Gfx::init(SDL_Renderer* renderer, const std::string& assetRoot) {
    r_ = renderer;
    root_ = assetRoot;
    if (TTF_Init() != 0) return false;
    SDL_SetRenderDrawBlendMode(r_, SDL_BLENDMODE_BLEND);
    return font(20, false) != nullptr;
}

void Gfx::shutdown() {
    for (auto& e : glyphs_) if (e.second.tex) SDL_DestroyTexture(e.second.tex);
    glyphs_.clear();
    for (auto& e : images_) if (e.second) SDL_DestroyTexture(e.second);
    images_.clear();
    if (stream_) SDL_DestroyTexture(stream_);
    stream_ = nullptr;
    for (auto& f : fonts_) if (f.second) TTF_CloseFont(f.second);
    fonts_.clear();
    TTF_Quit();
}

void Gfx::beginFrame() {}

// ---------------------------------------------------------------- images

SDL_Texture* Gfx::image(const char* path) {
    auto it = images_.find(path);
    if (it != images_.end()) return it->second;
    SDL_Texture* tex = IMG_LoadTexture(r_, (root_ + path).c_str());
    if (tex) {
        SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
        SDL_SetTextureScaleMode(tex, SDL_ScaleModeNearest);  // keep pixels sharp
    }
    images_[path] = tex;
    return tex;
}

void Gfx::drawImage(SDL_Texture* tex, SDL_FRect dst, Uint8 alpha) {
    if (!tex) return;
    SDL_SetTextureAlphaMod(tex, alpha);
    dst.x += ox_;
    dst.y += oy_;
    SDL_RenderCopyF(r_, tex, nullptr, &dst);
}

void Gfx::drawPixels(const uint8_t* rgba, int w, int h, bool changed, SDL_FRect dst) {
    if (!stream_ || w != streamW_ || h != streamH_) {
        if (stream_) SDL_DestroyTexture(stream_);
        stream_ = SDL_CreateTexture(r_, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STREAMING, w, h);  // R,G,B,A bytes
        streamW_ = w;
        streamH_ = h;
        changed = true;
    }
    if (!stream_) return;
    if (changed) SDL_UpdateTexture(stream_, nullptr, rgba, w * 4);
    dst.x += ox_;
    dst.y += oy_;
    SDL_RenderCopyF(r_, stream_, nullptr, &dst);
}

// ------------------------------------------------------------------ text

// Galmuri11 Bold: chunky 8-bit letters at a normal width. Its regular weight fills in
// the letters the bold one lacks (Cyrillic). Sizes are scaled so the letters match the
// line sizes the UI was laid out for, and nudged down to sit on the same baseline.
int fontSize(int px) { return std::max(8, (int)std::lround(px * 0.8f)); }
float fontDrop(int px) { return std::round(px * 0.625f - fontSize(px) * 0.55f); }

TTF_Font* Gfx::font(int px, bool fallback) {
    int key = px * 2 + (fallback ? 1 : 0);
    auto it = fonts_.find(key);
    if (it != fonts_.end()) return it->second;
    const char* file = fallback ? "fonts/Galmuri11.ttf" : "fonts/Galmuri11-Bold.ttf";
    TTF_Font* f = TTF_OpenFont((root_ + file).c_str(), fontSize(px));
    if (f) TTF_SetFontHinting(f, TTF_HINTING_MONO);
    fonts_[key] = f;
    return f;
}

// Copies a glyph onto a surface 1 px wider, drawn at x = 0 and x = 1. Frees the input.
static SDL_Surface* widenByOnePixel(SDL_Surface* src) {
    SDL_Surface* rgba = SDL_ConvertSurfaceFormat(src, SDL_PIXELFORMAT_RGBA32, 0);
    SDL_FreeSurface(src);
    if (!rgba) return nullptr;
    SDL_Surface* out = SDL_CreateRGBSurfaceWithFormat(0, rgba->w + 1, rgba->h, 32, SDL_PIXELFORMAT_RGBA32);
    if (out) {
        SDL_SetSurfaceBlendMode(rgba, SDL_BLENDMODE_BLEND);
        SDL_Rect at{0, 0, rgba->w, rgba->h};
        SDL_BlitSurface(rgba, nullptr, out, &at);
        at.x = 1;
        SDL_BlitSurface(rgba, nullptr, out, &at);
    }
    SDL_FreeSurface(rgba);
    return out;
}

const Gfx::Glyph* Gfx::glyph(uint32_t cp, int px, bool bold) {
    const uint64_t key = (uint64_t)(px * 2 + (bold ? 1 : 0)) << 32 | cp;
    auto it = glyphs_.find(key);
    if (it != glyphs_.end()) return &it->second;

    Glyph g{nullptr, 0, 0, 0};
    TTF_Font* f = font(px, false);
    bool thicken = false;  // regular-weight letter drawn among bold ones
    if (f && !TTF_GlyphIsProvided32(f, cp)) {
        TTF_Font* regular = font(px, true);  // the bold font lacks it: try the regular weight
        if (regular && TTF_GlyphIsProvided32(regular, cp)) { f = regular; thicken = true; }
        else cp = lookalikeGlyph(cp);        // still missing: draw a lookalike
    }
    if (f) {
        int minx, maxx, miny, maxy;
        if (TTF_GlyphMetrics32(f, cp, &minx, &maxx, &miny, &maxy, &g.advance) != 0) g.advance = 0;
        if (thicken) g.advance += 1;
        // Render white with no smoothing; color is applied as a tint when drawing.
        if (cp != ' ') {
            SDL_Surface* surf = TTF_RenderGlyph32_Solid(f, cp, SDL_Color{255, 255, 255, 255});
            if (surf && thicken) surf = widenByOnePixel(surf);  // pixel-art bold: the letter twice, 1 px apart
            if (surf) {
                g.tex = SDL_CreateTextureFromSurface(r_, surf);
                g.w = surf->w;
                g.h = surf->h;
                SDL_FreeSurface(surf);
                if (g.tex) SDL_SetTextureBlendMode(g.tex, SDL_BLENDMODE_BLEND);
            }
        }
    }
    return &(glyphs_[key] = g);
}

void Gfx::text(const std::string& s, float x, float y, int px, SDL_Color c, Align align, bool bold) {
    if (align == Align::Center) x -= textWidth(s, px, bold) / 2.0f;
    else if (align == Align::Right) x -= textWidth(s, px, bold);
    x = std::round(x);
    y = std::round(y) + fontDrop(px);
    for (size_t i = 0; i < s.size();) {
        const Glyph* g = glyph(nextCodepoint(s, i), px, bold);
        if (g->tex) {
            SDL_SetTextureColorMod(g->tex, c.r, c.g, c.b);
            SDL_SetTextureAlphaMod(g->tex, c.a);
            SDL_FRect dst{x + ox_, y + oy_, (float)g->w, (float)g->h};
            SDL_RenderCopyF(r_, g->tex, nullptr, &dst);
        }
        x += g->advance;
    }
}

float Gfx::textWidth(const std::string& s, int px, bool bold) {
    float w = 0;
    for (size_t i = 0; i < s.size();) w += glyph(nextCodepoint(s, i), px, bold)->advance;
    return w;
}

// ---------------------------------------------------------------- shapes

void Gfx::fillRect(SDL_FRect rect, SDL_Color c) {
    if (rect.w <= 0 || rect.h <= 0) return;
    SDL_SetRenderDrawColor(r_, c.r, c.g, c.b, c.a);
    rect.x += ox_;
    rect.y += oy_;
    SDL_RenderFillRectF(r_, &rect);
}

// Smooth shapes: a rounded rectangle is its 4 corner centers pushed out along
// a normal, so the edge at distance d is center + normal * d.
void Gfx::roundOutline(SDL_FRect rc, float r) {
    const int seg = std::clamp((int)(r / 2), 3, 16);  // points per corner
    const float x0 = rc.x + r + ox_, x1 = rc.x + rc.w - r + ox_;
    const float y0 = rc.y + r + oy_, y1 = rc.y + rc.h - r + oy_;
    const SDL_FPoint corners[4] = {{x1, y1}, {x0, y1}, {x0, y0}, {x1, y0}};  // clockwise from bottom-right
    outline_.clear();  // pairs: corner center, normal
    for (int k = 0; k < 4; ++k)
        for (int i = 0; i < seg; ++i) {
            const float a = (k + (float)i / seg) * 1.5707963f;
            outline_.push_back(corners[k]);
            outline_.push_back({std::cos(a), std::sin(a)});
        }
}

// Point i of the outline at distance d.
SDL_FPoint Gfx::outlineAt(int i, float d) const {
    const int n = (int)outline_.size() / 2;
    const SDL_FPoint c = outline_[2 * (i % n)], nm = outline_[2 * (i % n) + 1];
    return {c.x + nm.x * d, c.y + nm.y * d};
}

// Band between distances dIn and dOut, colored cIn on the inside and cOut outside.
void Gfx::outlineBand(float dIn, float dOut, SDL_Color cIn, SDL_Color cOut) {
    const int n = (int)outline_.size() / 2;
    for (int i = 0; i < n; ++i) {
        const SDL_Vertex q[4] = {vert(outlineAt(i, dIn), cIn), vert(outlineAt(i + 1, dIn), cIn),
                                 vert(outlineAt(i + 1, dOut), cOut), vert(outlineAt(i, dOut), cOut)};
        for (int k : {0, 1, 2, 0, 2, 3}) verts_.push_back(q[k]);
    }
}

// Filled shape: one fan from the middle, then a 1 px edge that fades out.
// Colors run from `top` to `bottom`, so the same call draws flat or shaded faces.
void Gfx::roundRectV(SDL_FRect rc, float radius, SDL_Color top, SDL_Color bottom) {
    if (rc.w <= 0 || rc.h <= 0) return;
    const float r = std::max(0.f, std::min({radius, rc.w / 2, rc.h / 2}));
    roundOutline(rc, r);
    auto colorAt = [&](SDL_FPoint p) {
        const float t = std::clamp((p.y - oy_ - rc.y) / rc.h, 0.f, 1.f);
        auto mix = [t](Uint8 a, Uint8 b) { return (Uint8)std::lround(a + (b - a) * t); };
        return SDL_Color{mix(top.r, bottom.r), mix(top.g, bottom.g), mix(top.b, bottom.b), mix(top.a, bottom.a)};
    };
    auto at = [&](SDL_FPoint p) { return vert(p, colorAt(p)); };
    auto faded = [&](SDL_FPoint p) { SDL_Color c = colorAt(p); c.a = 0; return vert(p, c); };

    verts_.clear();
    const SDL_FPoint mid{rc.x + rc.w / 2 + ox_, rc.y + rc.h / 2 + oy_};
    const int n = (int)outline_.size() / 2;
    for (int i = 0; i < n; ++i) {
        const SDL_FPoint a = outlineAt(i, r - 0.5f), b = outlineAt(i + 1, r - 0.5f);
        const SDL_FPoint fa = outlineAt(i, r + 0.5f), fb = outlineAt(i + 1, r + 0.5f);
        for (const SDL_Vertex& v : {at(mid), at(a), at(b)}) verts_.push_back(v);
        for (const SDL_Vertex& v : {at(a), at(b), faded(fb), at(a), faded(fb), faded(fa)}) verts_.push_back(v);
    }
    SDL_RenderGeometry(r_, nullptr, verts_.data(), (int)verts_.size(), nullptr, 0);
}

void Gfx::roundRect(SDL_FRect rc, float radius, SDL_Color c) { roundRectV(rc, radius, c, c); }

void Gfx::circle(float cx, float cy, float radius, SDL_Color c) {
    if (radius > 0) roundRectV({cx - radius, cy - radius, radius * 2, radius * 2}, radius, c, c);
}

void Gfx::ring(float cx, float cy, float radius, float thickness, SDL_Color c) {
    roundRing({cx - radius, cy - radius, radius * 2, radius * 2}, radius, thickness, c);
}

// Outline of a rounded rectangle, drawn inward from its edge.
void Gfx::roundRing(SDL_FRect rc, float radius, float thickness, SDL_Color c) {
    if (rc.w <= 0 || rc.h <= 0) return;
    radius = std::max(0.5f, std::min({radius, rc.w / 2, rc.h / 2}));
    const SDL_Color clear{c.r, c.g, c.b, 0};
    const float inner = std::max(0.5f, radius - thickness);
    roundOutline(rc, radius);
    verts_.clear();
    outlineBand(inner - 0.5f, inner + 0.5f, clear, c);  // soft inner edge
    outlineBand(inner + 0.5f, radius - 0.5f, c, c);
    outlineBand(radius - 0.5f, radius + 0.5f, c, clear);  // soft outer edge
    SDL_RenderGeometry(r_, nullptr, verts_.data(), (int)verts_.size(), nullptr, 0);
}

// Convex polygon as a triangle fan from its first corner.
void Gfx::polygon(const float* xs, const float* ys, int n, SDL_Color c) {
    if (n < 3) return;
    verts_.clear();
    for (int i = 1; i + 1 < n; ++i)
        for (int k : {0, i, i + 1}) verts_.push_back(vert({xs[k] + ox_, ys[k] + oy_}, c));
    SDL_RenderGeometry(r_, nullptr, verts_.data(), (int)verts_.size(), nullptr, 0);
}

void Gfx::line(float x1, float y1, float x2, float y2, float thickness, SDL_Color c) {
    SDL_FPoint p[2] = {{x1, y1}, {x2, y2}};
    polyline(p, 2, thickness, c);
}

// Thick line strip drawn as one quad per segment.
void Gfx::polyline(const SDL_FPoint* pts, int count, float thickness, SDL_Color c) {
    if (count < 2) return;
    std::vector<SDL_Vertex>& v = verts_;
    v.clear();
    const float h = thickness / 2;
    for (int i = 0; i + 1 < count; ++i) {
        SDL_FPoint a{pts[i].x + ox_, pts[i].y + oy_}, b{pts[i + 1].x + ox_, pts[i + 1].y + oy_};
        float dx = b.x - a.x, dy = b.y - a.y;
        float len = std::hypot(dx, dy);
        if (len < 0.001f) continue;
        float nx = -dy / len * h, ny = dx / len * h;  // offset to each side
        SDL_FPoint q[4] = {{a.x + nx, a.y + ny}, {b.x + nx, b.y + ny}, {b.x - nx, b.y - ny}, {a.x - nx, a.y - ny}};
        for (int k : {0, 1, 2, 0, 2, 3}) v.push_back(vert(q[k], c));
    }
    if (!v.empty()) SDL_RenderGeometry(r_, nullptr, v.data(), (int)v.size(), nullptr, 0);
}
