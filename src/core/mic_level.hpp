#pragma once
#include <cstdint>

// Loudness of a stretch of microphone samples, 0..1 of full scale.
struct MicLevel {
    float rms = 0;   // average loudness
    float peak = 0;  // loudest sample
};

// Reads `count` samples from a ring buffer of `size`, starting at `start` and wrapping.
MicLevel micLevel(const int16_t* ring, int size, int start, int count);

// Loudness on a 60 dB scale, for a meter: -60 dB or less = 0, full scale = 1.
float micMeter(float rms);
