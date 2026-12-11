#pragma once
#include <cstdint>

// The GamePad camera delivers NV12: a full-size Y (brightness) plane, then a
// half-size plane of interleaved U,V (color) pairs.
// Converts to RGBA, keeping every `step`-th pixel (step 2 = half size).
// `out` holds (width / step) * (height / step) pixels.
void nv12ToRgba(const uint8_t* y, const uint8_t* uv, int width, int height, int pitch, int step, uint8_t* out);
