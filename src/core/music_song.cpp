// The app's songs: original tunes in the style of old keygen music.
// Quiet on purpose: they play in the background.
#include "core/music.hpp"

namespace {
// ---- Chip: square lead, fast arpeggios, bouncing octave bass. A minor, 145 BPM.
const SongStyle kChipStyle{
    "rorororororororo",  // bass
    "x.x.x.xxx.x.x.xx",  // arpeggio hits
    "k.h.s.h.k.k.s.h.",  // drums
    "k.h.s.h.k.k.ssss",  // fill
    false, false, false, 20000.f, 5000.f,
};

const SongBar kChipBars[] = {
    // Part A
    {"A3 C4 E4",  "A5 . E5 A5 . C6 . B5 . A5 . E5 . G5 . A5", false},
    {"F3 A3 C4",  "- . C6 . A5 . F5 . A5 . C6 . D6 . C6 .", false},
    {"C3 E3 G3",  "E6 - - . D6 . C6 . G5 . C6 . E6 . G6 .", false},
    {"G3 B3 D4",  "D6 - - . B5 . G5 . B5 . D6 . B5 . G5 .", false},
    {"A3 C4 E4",  "A5 . E5 A5 . C6 . B5 . A5 . E5 . G5 . A5", false},
    {"F3 A3 C4",  "- . C6 . F6 . E6 . C6 . A5 . C6 . F6 .", false},
    {"D3 F3 A3",  "D6 . F6 . A6 - - . G6 . F6 . E6 . D6 .", false},
    {"E3 G#3 B3", "E6 - - . G#5 . B5 . E6 . D6 . B5 . G#5 .", true},
    // Part B
    {"F3 A3 C4",  "C6 - - . A5 . C6 . F6 - - . E6 . C6 .", false},
    {"G3 B3 D4",  "D6 - - . B5 . D6 . G6 - - . F6 . D6 .", false},
    {"E3 G3 B3",  "E6 . B5 . G5 . B5 . E6 . G6 . B6 . G6 .", false},
    {"A3 C4 E4",  "A6 - - - E6 - - . C6 - - . A5 . . .", false},
    {"F3 A3 C4",  "F6 . E6 . C6 . A5 . F6 . E6 . C6 . A5 .", false},
    {"G3 B3 D4",  "G6 . F6 . D6 . B5 . G6 . F6 . D6 . B5 .", false},
    {"E3 G#3 B3", "G#6 . E6 . B5 . G#5 . B5 . E6 . G#6 . B6 .", false},
    {"E3 G#3 B3", "E6 - - - - - - . B5 . . . G#5 . . .", true},
};
const Song kChip{"Chip Crack", 145, 0.45f, &kChipStyle, kChipBars, (int)(sizeof(kChipBars) / sizeof(kChipBars[0]))};

// ---- Electro/metal: galloping power chords, saw lead, pumping four-on-the-floor.
// E minor, 140 BPM. Dark tone (no hats, low cutoffs) so it never gets shrill.
const SongStyle kMetalStyle{
    "r.rrr.rrr.rrr.rr",  // bass follows the gallop
    "x.xxx.xxx.xxO...",  // guitar: palm-muted gallop, open chord at the end
    "k...s...k.k.s...",  // drums
    "k...s...k.k.ssss",  // fill
    true, true, true, 2200.f, 3200.f,
};

const SongBar kMetalBars[] = {
    // Part A
    {"E3 G3 B3",   "E5 . B4 . E5 . G5 . F#5 . E5 . D5 . B4 .", false},
    {"E3 G3 B3",   "E5 - - . G5 . B5 . A5 - G5 . F#5 . D5 .", false},
    {"C3 E3 G3",   "E5 - - . C5 . E5 . G5 - - . E5 . C5 .", false},
    {"D3 F#3 A3",  "F#5 - - . D5 . F#5 . A5 - - . F#5 . D5 .", false},
    {"E3 G3 B3",   "B5 . G5 . E5 . G5 . B5 . A5 . G5 . F#5 .", false},
    {"E3 G3 B3",   "G5 - - . E5 . B4 . E5 . G5 . A5 . B5 .", false},
    {"C3 E3 G3",   "C6 - - . B5 . G5 . E5 . G5 . A5 . G5 .", false},
    {"B2 D#3 F#3", "F#5 - - . D#5 . B4 . D#5 . F#5 . A5 . B5 .", true},
    // Part B
    {"A2 C3 E3",   "A4 . C5 . E5 . A5 - - . G5 . E5 . C5 .", false},
    {"C3 E3 G3",   "C5 . E5 . G5 . C6 - - . B5 . G5 . E5 .", false},
    {"G2 B2 D3",   "B4 . D5 . G5 . B5 - - . A5 . G5 . D5 .", false},
    {"D3 F#3 A3",  "F#5 - - - A5 - - - D5 - - - . . . .", false},
    {"A2 C3 E3",   "E5 . A5 . E5 . A5 . C6 . B5 . A5 . E5 .", false},
    {"C3 E3 G3",   "G5 . E5 . G5 . C6 . B5 . G5 . E5 . G5 .", false},
    {"B2 D#3 F#3", "F#5 . D#5 . F#5 . B5 . A5 . F#5 . D#5 . B4 .", false},
    {"B2 D#3 F#3", "B4 - - - - - - . . . . . . . . .", true},
};
const Song kMetal{"Steel Keygen", 140, 0.4f, &kMetalStyle, kMetalBars, (int)(sizeof(kMetalBars) / sizeof(kMetalBars[0]))};

// ---- Neon Forge: D minor, 150 BPM. Busier gallop, kick on the "and" of 2.
const SongStyle kForgeStyle{
    "rrr.rrr.rrr.r.r.",
    "xxx.xxx.xxx.x.O.",
    "k...s..kk...s...",
    "k...s..kk.ssssss",
    true, true, true, 2200.f, 3200.f,
};

const SongBar kForgeBars[] = {
    // Part A
    {"D3 F3 A3",   "D5 . A4 . D5 . F5 . E5 . D5 . C5 . A4 .", false},
    {"Bb2 D3 F3",  "Bb4 . D5 . F5 - - . E5 . D5 . Bb4 . D5 .", false},
    {"F2 A2 C3",   "C5 . F5 . A5 - - . G5 . F5 . C5 . F5 .", false},
    {"C3 E3 G3",   "E5 - - . G5 . E5 . C5 - - . D5 . E5 .", false},
    {"D3 F3 A3",   "F5 . E5 . D5 . A4 . D5 . F5 . A5 . G5 .", false},
    {"Bb2 D3 F3",  "F5 - - . D5 . Bb4 . D5 . F5 . Bb5 . A5 .", false},
    {"G2 Bb2 D3",  "G5 - - . D5 . Bb4 . G4 . Bb4 . D5 . G5 .", false},
    {"A2 C#3 E3",  "A5 - - . E5 . C#5 . A4 . C#5 . E5 . G5 .", true},
    // Part B
    {"Bb2 D3 F3",  "F5 . D5 . F5 . Bb5 - - . A5 . F5 . D5 .", false},
    {"C3 E3 G3",   "G5 . E5 . G5 . C6 - - . Bb5 . G5 . E5 .", false},
    {"D3 F3 A3",   "A5 - - - F5 - - - D5 - - . E5 . F5 .", false},
    {"D3 F3 A3",   "D5 . F5 . A5 . D6 . C6 . A5 . F5 . E5 .", false},
    {"G2 Bb2 D3",  "D5 . G5 . Bb5 . G5 . D5 . G5 . Bb5 . D6 .", false},
    {"A2 C#3 E3",  "C#6 - - . A5 . E5 . C#5 . E5 . A5 . C#6 .", false},
    {"D3 F3 A3",   "D6 - - . A5 . F5 . D5 . F5 . A5 . F5 .", false},
    {"A2 C#3 E3",  "E5 - - - C#5 - - - A4 - - - . . . .", true},
};
const Song kForge{"Neon Forge", 150, 0.4f, &kForgeStyle, kForgeBars, (int)(sizeof(kForgeBars) / sizeof(kForgeBars[0]))};

// ---- Iron Pulse: F# minor, 124 BPM. Heavy and half-time, long open chords.
const SongStyle kPulseStyle{
    "r...r.r.r...r.r.",
    "O...x.x.x.xxO...",
    "k.k.s...k.k.s.k.",
    "k.k.s...kkkkssss",
    true, true, true, 2000.f, 3000.f,
};

const SongBar kPulseBars[] = {
    // Part A
    {"F#3 A3 C#4", "F#5 - - . C#5 . F#5 . A5 - - . G#5 . F#5 .", false},
    {"D3 F#3 A3",  "F#5 - - . D5 . F#5 . A5 . B5 . A5 . F#5 .", false},
    {"A2 C#3 E3",  "E5 - - . C#5 . E5 . A5 - - . G#5 . E5 .", false},
    {"E3 G#3 B3",  "G#5 - - - E5 - - - B4 - - . C#5 . D5 .", false},
    {"F#3 A3 C#4", "C#6 . A5 . F#5 . A5 . C#6 . B5 . A5 . G#5 .", false},
    {"D3 F#3 A3",  "A5 - - . F#5 . D5 . F#5 . A5 . B5 . A5 .", false},
    {"B2 D3 F#3",  "B5 - - . F#5 . D5 . B4 . D5 . F#5 . B5 .", false},
    {"C#3 F3 G#3", "G#5 - - . F5 . C#5 . F5 . G#5 . C#6 . B5 .", true},
    // Part B
    {"B2 D3 F#3",  "D5 . F#5 . B5 . A5 . F#5 . D5 . F#5 . A5 .", false},
    {"D3 F#3 A3",  "F#5 . A5 . D6 . C#6 . A5 . F#5 . A5 . B5 .", false},
    {"A2 C#3 E3",  "C#6 - - . B5 . A5 . E5 . A5 . C#6 . E6 .", false},
    {"E3 G#3 B3",  "B5 - - - G#5 - - - E5 - - - . . . .", false},
    {"B2 D3 F#3",  "F#5 . D5 . B4 . D5 . F#5 . B5 . A5 . F#5 .", false},
    {"D3 F#3 A3",  "A5 . F#5 . D5 . F#5 . A5 . D6 . C#6 . A5 .", false},
    {"C#3 F3 G#3", "G#5 - - . F5 . C#5 . G#4 . C#5 . F5 . G#5 .", false},
    {"C#3 F3 G#3", "F5 - - - - - - . C#5 . . . G#4 . . .", true},
};
const Song kPulse{"Iron Pulse", 124, 0.42f, &kPulseStyle, kPulseBars, (int)(sizeof(kPulseBars) / sizeof(kPulseBars[0]))};

// ---- Overclock: G minor, 160 BPM. Fast, driving 16th bass, tremolo chords.
const SongStyle kOverclockStyle{
    "rrrrrrrrrrrrrror",
    "x.x.x.x.x.x.x.O.",
    "k...s...k...s.k.",
    "k...s...kkk.ssss",
    true, true, true, 2200.f, 3200.f,
};

const SongBar kOverclockBars[] = {
    // Part A
    {"G2 Bb2 D3",  "G4 . Bb4 . D5 . G5 . F5 . D5 . Bb4 . D5 .", false},
    {"Eb3 G3 Bb3", "Eb5 - - . G5 . Bb5 . G5 . Eb5 . Bb4 . G4 .", false},
    {"Bb2 D3 F3",  "F5 - - . D5 . Bb4 . D5 . F5 . Bb5 . A5 .", false},
    {"F2 A2 C3",   "A5 - - . F5 . C5 . A4 . C5 . F5 . A5 .", false},
    {"G2 Bb2 D3",  "Bb5 . A5 . G5 . D5 . G5 . A5 . Bb5 . C6 .", false},
    {"Eb3 G3 Bb3", "Bb5 - - . G5 . Eb5 . G5 . Bb5 . C6 . D6 .", false},
    {"C3 Eb3 G3",  "Eb6 - - . C6 . G5 . Eb5 . G5 . C6 . Bb5 .", false},
    {"D3 F#3 A3",  "A5 - - . F#5 . D5 . A4 . D5 . F#5 . A5 .", true},
    // Part B
    {"Eb3 G3 Bb3", "G5 . Bb5 . G5 . Eb5 . G5 . Bb5 . Eb6 . D6 .", false},
    {"F2 A2 C3",   "C6 . A5 . F5 . A5 . C6 . A5 . F5 . Eb5 .", false},
    {"G2 Bb2 D3",  "D5 - - - G5 - - - Bb5 - - . A5 . G5 .", false},
    {"G2 Bb2 D3",  "D6 - - - - - - . Bb5 . A5 . G5 . F5 .", false},
    {"C3 Eb3 G3",  "Eb5 . G5 . C6 . G5 . Eb5 . G5 . C6 . D6 .", false},
    {"D3 F#3 A3",  "F#5 . A5 . D6 . A5 . F#5 . A5 . D6 . C6 .", false},
    {"G2 Bb2 D3",  "Bb5 . G5 . D5 . G5 . Bb5 . D6 . Bb5 . A5 .", false},
    {"D3 F#3 A3",  "F#5 - - - A5 - - - D6 - - - . . . .", true},
};
const Song kOverclock{"Overclock", 160, 0.38f, &kOverclockStyle, kOverclockBars,
                      (int)(sizeof(kOverclockBars) / sizeof(kOverclockBars[0]))};
}  // namespace

const Song& chipSong() { return kChip; }
const Song& metalSong() { return kMetal; }

const std::vector<const Song*>& playlistSongs() {
    static const std::vector<const Song*> list = {&kMetal, &kForge, &kPulse, &kOverclock};
    return list;
}
