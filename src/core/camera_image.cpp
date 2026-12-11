#include "core/camera_image.hpp"

namespace {
uint8_t clamp8(int v) { return v < 0 ? 0 : v > 255 ? 255 : (uint8_t)v; }
}

// BT.601 limited range, in fixed point (x256).
void nv12ToRgba(const uint8_t* y, const uint8_t* uv, int width, int height, int pitch, int step, uint8_t* out) {
    for (int row = 0; row + step <= height; row += step) {
        const uint8_t* yRow = y + row * pitch;
        const uint8_t* uvRow = uv + (row / 2) * pitch;
        for (int col = 0; col + step <= width; col += step) {
            const int c = 298 * (yRow[col] - 16);
            const int u = uvRow[col & ~1] - 128, v = uvRow[(col & ~1) + 1] - 128;
            *out++ = clamp8((c + 409 * v + 128) >> 8);
            *out++ = clamp8((c - 100 * u - 208 * v + 128) >> 8);
            *out++ = clamp8((c + 516 * u + 128) >> 8);
            *out++ = 255;
        }
    }
}
