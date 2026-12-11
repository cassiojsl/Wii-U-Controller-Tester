#include "check.hpp"
#include "core/mic_level.hpp"
#include <vector>

TEST(mic_level_of_silence_is_zero) {
    std::vector<int16_t> ring(64, 0);
    MicLevel m = micLevel(ring.data(), 64, 0, 64);
    CHECK(m.rms == 0);
    CHECK(m.peak == 0);
}

TEST(mic_level_of_full_square_wave_is_one) {
    std::vector<int16_t> ring(64);
    for (int i = 0; i < 64; ++i) ring[i] = (i & 1) ? 32767 : -32767;
    MicLevel m = micLevel(ring.data(), 64, 0, 64);
    CHECK_NEAR(m.rms, 1.0, 1e-3);
    CHECK_NEAR(m.peak, 1.0, 1e-3);
}

TEST(mic_level_wraps_around_the_ring) {
    // Only the last 2 and first 2 samples are read; they are loud, the rest is silent.
    std::vector<int16_t> ring(16, 0);
    ring[14] = ring[15] = ring[0] = ring[1] = 16384;
    MicLevel m = micLevel(ring.data(), 16, 14, 4);
    CHECK_NEAR(m.rms, 0.5, 1e-3);
    CHECK_NEAR(m.peak, 0.5, 1e-3);
}

TEST(mic_level_with_nothing_to_read_is_zero) {
    std::vector<int16_t> ring(16, 1000);
    MicLevel m = micLevel(ring.data(), 16, 3, 0);
    CHECK(m.rms == 0);
}

TEST(mic_meter_uses_a_60_db_scale) {
    CHECK_NEAR(micMeter(1.0f), 1.0, 1e-4);     // full scale
    CHECK_NEAR(micMeter(0.001f), 0.0, 1e-4);   // -60 dB and below: empty
    CHECK_NEAR(micMeter(0.0316228f), 0.5, 1e-3);  // -30 dB: half
    CHECK(micMeter(0) == 0);
}
