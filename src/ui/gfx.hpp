#pragma once
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

enum class Align { Left, Center, Right };

// Thin drawing layer over SDL: pixel-art shapes, cached text and images.
class Gfx {
public:
    // assetRoot: folder that holds img/ and fonts/ (ends with '/').
    bool init(SDL_Renderer* renderer, const std::string& assetRoot);
    void shutdown();
    void beginFrame();  // call once per frame

    SDL_Renderer* renderer() const { return r_; }

    // Shift everything drawn after this call (for slide animations). Taps are not shifted.
    void setOffset(float x, float y) { ox_ = x; oy_ = y; }

    SDL_Texture* image(const char* path);  // cached; nullptr if missing
    void drawImage(SDL_Texture* tex, SDL_FRect dst, Uint8 alpha = 255);
    // Live picture (the camera): RGBA pixels, uploaded only when `changed`.
    void drawPixels(const uint8_t* rgba, int w, int h, bool changed, SDL_FRect dst);

    // y is the top of the text.
    void text(const std::string& s, float x, float y, int px, SDL_Color c,
              Align align = Align::Left, bool bold = false);
    float textWidth(const std::string& s, int px, bool bold = false);

    void fillRect(SDL_FRect rect, SDL_Color c);
    // Shapes have smooth (anti-aliased) edges.
    void roundRect(SDL_FRect rect, float radius, SDL_Color c);
    void roundRectV(SDL_FRect rect, float radius, SDL_Color top, SDL_Color bottom);  // vertical gradient
    void circle(float cx, float cy, float radius, SDL_Color c);
    void ring(float cx, float cy, float radius, float thickness, SDL_Color c);
    void roundRing(SDL_FRect rect, float radius, float thickness, SDL_Color c);
    void polygon(const float* xs, const float* ys, int n, SDL_Color c);  // convex, filled
    void line(float x1, float y1, float x2, float y2, float thickness, SDL_Color c);
    void polyline(const SDL_FPoint* pts, int count, float thickness, SDL_Color c);

private:
    // One rendered character. Text is drawn glyph by glyph, so changing
    // numbers reuse the same few textures instead of making new ones each frame.
    struct Glyph {
        SDL_Texture* tex;
        int w, h, advance;
    };
    TTF_Font* font(int px, bool fallback);
    const Glyph* glyph(uint32_t codepoint, int px, bool bold);

    SDL_Renderer* r_ = nullptr;
    std::string root_;
    std::map<int, TTF_Font*> fonts_;  // key: px * 2 + fallback
    std::unordered_map<uint64_t, Glyph> glyphs_;  // key: font key << 32 | codepoint
    std::unordered_map<std::string, SDL_Texture*> images_;
    SDL_Texture* stream_ = nullptr;  // drawPixels() texture
    int streamW_ = 0, streamH_ = 0;
    // Helpers for the shapes (see gfx.cpp).
    void roundOutline(SDL_FRect rc, float radius);
    SDL_FPoint outlineAt(int i, float d) const;
    void outlineBand(float dIn, float dOut, SDL_Color cIn, SDL_Color cOut);

    std::vector<SDL_Vertex> verts_;  // reused by polyline and smooth shapes
    std::vector<SDL_FPoint> outline_;  // corner centers + normals for smooth shapes
    float ox_ = 0, oy_ = 0;          // draw offset
};
