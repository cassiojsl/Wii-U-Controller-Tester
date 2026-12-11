#include "check.hpp"
#include "core/sound_test.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace {
// Sign changes in a slice: twice the frequency times the length.
int zeroCrossings(const std::vector<int16_t>& pcm, size_t from, size_t to) {
    int n = 0;
    for (size_t i = from + 1; i < to; ++i) if ((pcm[i - 1] < 0) != (pcm[i] < 0)) ++n;
    return n;
}
}  // namespace

TEST(gains_play_on_the_chosen_side_of_the_gamepad_only) {
    ChannelGains g = soundGains(SoundSide::Left);
    CHECK(g.drcL > 0); CHECK(g.drcR == 0);
    g = soundGains(SoundSide::Right);
    CHECK(g.drcL == 0); CHECK(g.drcR > 0);
    g = soundGains(SoundSide::Both);
    CHECK(g.drcL > 0); CHECK(g.drcL == g.drcR);
}
TEST(beep_tone_has_sound_and_gaps) {
    const int rate = 48000;
    std::vector<int16_t> pcm = makeTone(Tone::Beep, rate);
    CHECK(pcm.size() == (size_t)(rate * 0.4));
    int peak = 0;
    for (int16_t v : pcm) peak = std::max(peak, std::abs((int)v));
    CHECK(peak > 8000); CHECK(peak < 32767);
    int silentTail = 0;  // second half is a pause
    for (size_t i = pcm.size() / 2 + 100; i < pcm.size(); ++i) if (pcm[i] == 0) ++silentTail;
    CHECK(silentTail > (int)pcm.size() / 2 - 200);
}
TEST(sweep_rises_in_pitch) {
    const int rate = 48000;
    std::vector<int16_t> pcm = makeTone(Tone::Sweep, rate);
    CHECK(pcm.size() == (size_t)(rate * 4));
    const size_t q = rate / 4;
    CHECK(zeroCrossings(pcm, pcm.size() - q, pcm.size()) > 10 * zeroCrossings(pcm, 0, q));
}
TEST(music_plays_only_when_on_foreground_and_not_testing_sound) {
    CHECK(musicShouldPlay(true, false, true));
    CHECK(!musicShouldPlay(false, false, true));   // turned off
    CHECK(!musicShouldPlay(true, true, true));     // on the Sound tab
    CHECK(!musicShouldPlay(true, false, false));   // HOME menu
}

TEST(navigation_click_is_short_and_soft) {
    const std::vector<int16_t> c = makeClick(48000);
    CHECK(c.size() >= 48000 * 0.02 && c.size() <= 48000 * 0.06);  // 20-60 ms
    int peak = 0;
    for (int16_t s : c) peak = std::max(peak, std::abs((int)s));
    CHECK(peak > 32767 * 0.05);   // audible
    CHECK(peak < 32767 * 0.25);   // but soft
    CHECK(std::abs((int)c.back()) < 300);  // fades out: no pop at the end
}
