#pragma once
#include <cstdint>
#include <vector>

// Tiny synth for the background music, in the style of old tracker
// "keygen" tunes. A song is a list of bars; each bar has 16 steps (16th notes).

// One bar. Melody tokens, one per step: a note ("C5", "Bb4", "G#3"),
// "-" to hold the previous note, "." for silence.
struct SongBar {
    const char* chord;   // 3 or 4 chord notes, lowest first, e.g. "A3 C4 E4"
    const char* melody;  // 16 tokens
    bool fill;           // drum fill at the end of the bar
};

// How a song sounds. Patterns are 16 characters, one per step.
struct SongStyle {
    const char* bass;     // 'r' root, 'o' octave up, '.' rest
    const char* harmony;  // 'x' short hit, 'O' long hit, '.' let it ring
    const char* drums;    // 'k' kick, 's' snare, 'h' hat, '.'
    const char* fill;     // drums for fill bars
    bool guitar;          // distorted power chords instead of a chip arpeggio
    bool sawLead;         // two detuned saws (electro) instead of a square
    bool pump;            // duck bass and harmony on each kick (electro "pumping")
    float leadCutoffHz;   // lead tone: lower = darker
    float cutoffHz;       // whole mix tone: lower = fewer highs
};

struct Song {
    const char* name;
    int bpm;
    float volume;  // 0..1, master level
    const SongStyle* style;
    const SongBar* bars;
    int barCount;
};

const Song& chipSong();   // square lead, fast arpeggios (A minor, 145 BPM)
const Song& metalSong();  // electro/metal: power chords, saw lead (E minor, 140 BPM)
const std::vector<const Song*>& playlistSongs();  // what the app plays, in order

float noteFreq(const char* name);   // Hz, or 0 if the name is not a note
bool songIsValid(const Song& s);    // every bar parses to 16 steps and a chord
double songSeconds(const Song& s);  // length of one loop

class Synth {
public:
    Synth(const Song& song, int sampleRate);
    void render(int16_t* stereo, int frames);  // interleaved L/R, loops forever
    void reset();                               // back to the first step, all voices silent

private:
    struct Voice {
        float freq = 0, phase = 0, phase2 = 0, env = 0, age = 0, decay = 0.1f;
        bool gate = false;
    };
    struct Drum {
        float env = 0, phase = 0, age = 0;
    };
    struct Step {
        float lead = 0;       // >0 note on, 0 hold, <0 release
        float chord[4] = {};  // harmony notes
        int chordSize = 0;
        float root = 0;       // lowest chord note, an octave down
        float bass = 0;       // >0 note on, 0 rest
        char harm = '.';      // 'x', 'O' or '.'
        char drum = '.';
    };

    void startStep(const Step& st);
    float harmony(float dt);
    void nextSample(float& left, float& right);

    const SongStyle& style_;
    std::vector<Step> steps_;
    int rate_;
    float volume_;
    double stepLen_;      // seconds per 16th
    double stepPos_ = 0;  // seconds into the current step
    size_t step_ = 0;
    bool started_ = false;
    Voice lead_, harm_, bass_;
    float gtrPhase_[3] = {};  // power chord: root, fifth, octave
    const Step* cur_ = nullptr;
    Drum kick_, snare_, hat_;
    uint16_t lfsr_ = 1;
    std::vector<float> echo_;
    size_t echoPos_ = 0;
    float leadLp_ = 0, gtrLp1_ = 0, gtrLp2_ = 0, snareLp_ = 0, lpL_ = 0, lpR_ = 0;
};

// Plays songs one after another: each loops twice, fades out, then the next starts.
// All synths are built up front, so switching never allocates (safe in the audio thread).
// In-app music level: 70% of the songs' own level, so it stays in the background.
constexpr float kMusicVolume = 0.7f;

class Playlist {
public:
    static constexpr int kLoopsPerSong = 2;
    static constexpr double kFadeSeconds = 1.5;
    Playlist(const std::vector<const Song*>& songs, int sampleRate);
    void render(int16_t* stereo, int frames);
    int current() const { return cur_; }
    void setVolume(float v) { volume_ = v; }  // 0..1

private:
    void start(int index);
    std::vector<Synth> synths_;
    std::vector<long> lengths_;  // frames per song turn
    int rate_;
    int cur_ = 0;
    long played_ = 0;  // frames of the current song so far
    float volume_ = 1.0f;
};
