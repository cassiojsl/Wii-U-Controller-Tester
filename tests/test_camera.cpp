#include "check.hpp"
#include "core/camera_image.hpp"
#include <cstdlib>
#include <vector>

namespace {
// A 4x2 NV12 frame (pitch 4) filled with one color.
struct Frame {
    std::vector<uint8_t> y = std::vector<uint8_t>(8), uv = std::vector<uint8_t>(4);
    Frame(uint8_t Y, uint8_t U, uint8_t V) {
        for (auto& p : y) p = Y;
        for (size_t i = 0; i < uv.size(); i += 2) { uv[i] = U; uv[i + 1] = V; }
    }
};
bool near(int a, int b) { return std::abs(a - b) <= 3; }
}  // namespace

TEST(nv12_white_and_black) {
    uint8_t out[4 * 2 * 4];
    Frame white(235, 128, 128);
    nv12ToRgba(white.y.data(), white.uv.data(), 4, 2, 4, 1, out);
    CHECK(out[0] == 255 && out[1] == 255 && out[2] == 255 && out[3] == 255);
    Frame black(16, 128, 128);
    nv12ToRgba(black.y.data(), black.uv.data(), 4, 2, 4, 1, out);
    CHECK(out[0] == 0 && out[1] == 0 && out[2] == 0);
}

TEST(nv12_pure_red) {
    // BT.601 limited range red: Y 81, U 90, V 240.
    uint8_t out[4 * 2 * 4];
    Frame red(81, 90, 240);
    nv12ToRgba(red.y.data(), red.uv.data(), 4, 2, 4, 1, out);
    CHECK(near(out[0], 255));
    CHECK(near(out[1], 0));
    CHECK(near(out[2], 0));
}

TEST(nv12_step_halves_the_size) {
    // Step 2 keeps every other pixel: a 4x2 frame becomes 2x1.
    uint8_t out[2 * 1 * 4] = {};
    Frame f(126, 128, 128);
    f.y[2] = 235;  // third pixel of the first row is the second output pixel
    nv12ToRgba(f.y.data(), f.uv.data(), 4, 2, 4, 2, out);
    CHECK(near(out[0], 128));
    CHECK(out[4] == 255);
}
