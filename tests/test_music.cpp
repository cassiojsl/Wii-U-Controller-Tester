#include "check.hpp"
#include "core/music.hpp"
#include <cmath>
#include <vector>
#include <string>

TEST(note_names_map_to_frequencies) {
    CHECK_NEAR(noteFreq("A4"), 440.0, 1e-3);
    CHECK_NEAR(noteFreq("C4"), 261.626, 1e-2);
    CHECK_NEAR(noteFreq("Bb3"), 233.082, 1e-2);
    CHECK_NEAR(noteFreq("F#5"), 739.989, 1e-2);
    CHECK(noteFreq("H4") == 0);
    CHECK(noteFreq("") == 0);
}
TEST(every_bar_of_the_song_is_well_formed) {
    CHECK(songIsValid(metalSong()));
}
TEST(song_length_follows_tempo) {
    const Song& s = metalSong();
    CHECK_NEAR(songSeconds(s), s.barCount * 4 * 60.0 / s.bpm, 1e-9);
}
TEST(synth_output_is_audible_and_never_clips) {
    Synth syn(metalSong(), 48000);
    std::vector<int16_t> buf(48000 * 2);
    syn.render(buf.data(), 48000);
    double peak = 0, energy = 0;
    for (int16_t v : buf) { peak = std::fmax(peak, std::fabs((double)v)); energy += (double)v * v; }
    CHECK(peak > 2000);                          // audible
    CHECK(peak < 32767 / 2);                     // quiet background level: at least 6 dB of headroom
    CHECK(std::sqrt(energy / buf.size()) > 300);
}
TEST(synth_is_deterministic) {
    Synth a(metalSong(), 48000), b(metalSong(), 48000);
    std::vector<int16_t> x(4096 * 2), y(4096 * 2);
    a.render(x.data(), 4096);
    b.render(y.data(), 4096);
    CHECK(x == y);
}

TEST(song_volume_scales_output) {
    Song loud = metalSong(), soft = metalSong();
    loud.volume = 1.0f;
    soft.volume = 0.25f;
    Synth a(loud, 48000), b(soft, 48000);
    std::vector<int16_t> x(24000 * 2), y(24000 * 2);
    a.render(x.data(), 24000);
    b.render(y.data(), 24000);
    double ex = 0, ey = 0;
    for (size_t i = 0; i < x.size(); ++i) { ex += (double)x[i] * x[i]; ey += (double)y[i] * y[i]; }
    CHECK(ey < ex * 0.2);
}

namespace {
struct Measure { double rms, treble; };
// treble: energy of the sample-to-sample change vs. total energy (more highs = bigger).
Measure measure(const Song& song) {
    Synth syn(song, 48000);
    std::vector<int16_t> buf(48000 * 4 * 2);
    syn.render(buf.data(), 48000 * 4);
    double e = 0, d = 0;
    for (size_t i = 2; i < buf.size(); ++i) {
        e += (double)buf[i] * buf[i];
        const double diff = (double)buf[i] - buf[i - 2];  // same channel
        d += diff * diff;
    }
    return {std::sqrt(e / buf.size()), d / e};
}
}  // namespace

TEST(both_songs_are_well_formed) {
    CHECK(songIsValid(chipSong()));
    CHECK(songIsValid(metalSong()));
}
TEST(playlist_has_several_distinct_songs) {
    const std::vector<const Song*>& list = playlistSongs();
    CHECK(list.size() >= 4);
    CHECK(list[0] == &metalSong());
    for (size_t i = 0; i < list.size(); ++i)
        for (size_t j = i + 1; j < list.size(); ++j) CHECK(std::string(list[i]->name) != list[j]->name);
}
TEST(every_playlist_song_is_valid_quiet_and_dark) {
    const Measure chip = measure(chipSong());
    for (const Song* s : playlistSongs()) {
        CHECK(songIsValid(*s));
        const Measure m = measure(*s);
        CHECK(m.rms < chip.rms);
        CHECK(m.treble < chip.treble * 0.5);
    }
}
TEST(synth_reset_starts_the_song_over) {
    Synth syn(metalSong(), 8000);
    std::vector<int16_t> a(4000 * 2), b(4000 * 2);
    syn.render(a.data(), 4000);
    syn.reset();
    syn.render(b.data(), 4000);
    CHECK(a == b);
}
TEST(playlist_moves_on_after_two_loops_and_wraps) {
    const int rate = 8000;
    Playlist p(playlistSongs(), rate);
    CHECK(p.current() == 0);
    std::vector<int16_t> buf;
    for (size_t i = 0; i < playlistSongs().size(); ++i) {
        // Two loops of this song, minus what the previous round already played past its end.
        const int frames = (int)(songSeconds(*playlistSongs()[i]) * 2 * rate) + (i == 0 ? 10 : 0);
        buf.resize((size_t)frames * 2);
        p.render(buf.data(), frames);
        CHECK(p.current() == (int)((i + 1) % playlistSongs().size()));
    }
}
TEST(playlist_fades_out_before_the_next_song) {
    const int rate = 8000;
    Playlist p(playlistSongs(), rate);
    const double len = songSeconds(metalSong()) * 2;
    const int frames = (int)((len - 0.25) * rate);
    std::vector<int16_t> buf((size_t)frames * 2);
    p.render(buf.data(), frames);
    auto rms = [&](int from, int count) {
        double e = 0;
        for (int i = from; i < from + count; ++i) e += (double)buf[2 * i] * buf[2 * i];
        return std::sqrt(e / count);
    };
    CHECK(rms(frames - rate / 5, rate / 5) < rms(frames / 2, rate) * 0.5);
}
TEST(metal_song_is_quieter_and_darker_than_chip_song) {
    const Measure chip = measure(chipSong()), metal = measure(metalSong());
    CHECK(metal.rms < chip.rms);
    CHECK(metal.treble < chip.treble * 0.5);
}

TEST(playlist_volume_scales_the_output) {
    Playlist full(playlistSongs(), 22050), soft(playlistSongs(), 22050);
    soft.setVolume(kMusicVolume);
    std::vector<int16_t> a(4096 * 2), b(4096 * 2);
    full.render(a.data(), 4096);
    soft.render(b.data(), 4096);
    double ea = 0, eb = 0;
    for (size_t i = 0; i < a.size(); ++i) { ea += std::abs(a[i]); eb += std::abs(b[i]); }
    CHECK(ea > 0);
    CHECK(std::fabs(eb / ea - 0.7) < 0.02);
    CHECK(kMusicVolume == 0.7f);
}
