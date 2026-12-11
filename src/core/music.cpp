#include "core/music.hpp"
#include <algorithm>
#include <cmath>
#include <string>

namespace {
constexpr float kTwoPi = 6.2831853f;
constexpr int kStepsPerBar = 16;
constexpr float kArpRate = 50.f;  // chord notes per second in the fast "chip" arpeggio

// Splits "C5 . - E5" into tokens.
std::vector<std::string> tokens(const char* text) {
    std::vector<std::string> out;
    std::string cur;
    for (const char* p = text; p && *p; ++p) {
        if (*p == ' ') {
            if (!cur.empty()) out.push_back(cur);
            cur.clear();
        } else {
            cur += *p;
        }
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

std::vector<float> chordFreqs(const char* chord) {
    std::vector<float> out;
    for (const std::string& t : tokens(chord)) out.push_back(noteFreq(t.c_str()));
    return out;
}

float pulse(float phase, float duty) { return phase < duty ? 1.f : -1.f; }
float saw(float phase) { return 2.f * phase - 1.f; }

// One-pole low-pass: smooths `state` toward `in`. Lower cutoff = darker sound.
float lowpass(float& state, float in, float cutoffHz, float dt) {
    state += (in - state) * (1.f - std::exp(-kTwoPi * cutoffHz * dt));
    return state;
}

float wrap(float phase) { return phase - std::floor(phase); }
}  // namespace

float noteFreq(const char* name) {
    static const int kSemis[7] = {9, 11, 0, 2, 4, 5, 7};  // A B C D E F G
    if (!name || name[0] < 'A' || name[0] > 'G') return 0;
    int semi = kSemis[name[0] - 'A'];
    const char* p = name + 1;
    if (*p == '#') { ++semi; ++p; }
    else if (*p == 'b') { --semi; ++p; }
    if (*p < '0' || *p > '8' || p[1] != '\0') return 0;
    const int midi = (*p - '0' + 1) * 12 + semi;
    return 440.f * std::pow(2.f, (midi - 69) / 12.f);
}

bool songIsValid(const Song& s) {
    if (s.bpm <= 0 || s.barCount <= 0) return false;
    for (int b = 0; b < s.barCount; ++b) {
        const std::vector<std::string> mel = tokens(s.bars[b].melody);
        if (mel.size() != kStepsPerBar) return false;
        for (const std::string& t : mel)
            if (t != "-" && t != "." && noteFreq(t.c_str()) == 0) return false;
        const std::vector<float> chord = chordFreqs(s.bars[b].chord);
        if (chord.size() < 3) return false;
        for (float f : chord) if (f == 0) return false;
    }
    return true;
}

double songSeconds(const Song& s) { return s.barCount * 4 * 60.0 / s.bpm; }

Synth::Synth(const Song& song, int sampleRate)
    : style_(*song.style), rate_(sampleRate), volume_(song.volume), stepLen_(60.0 / song.bpm / 4) {
    // Turn the text into one Step per 16th note.
    for (int b = 0; b < song.barCount; ++b) {
        const SongBar& bar = song.bars[b];
        const std::vector<std::string> mel = tokens(bar.melody);
        const std::vector<float> chord = chordFreqs(bar.chord);
        const float root = chord[0] / 2;  // bass and guitar sit an octave below the chord
        const char* drums = bar.fill ? style_.fill : style_.drums;

        for (int i = 0; i < kStepsPerBar; ++i) {
            Step st;
            const std::string& t = mel[i];
            st.lead = t == "-" ? 0.f : t == "." ? -1.f : noteFreq(t.c_str());
            st.chordSize = (int)std::min<size_t>(chord.size(), 4);
            for (int k = 0; k < st.chordSize; ++k) st.chord[k] = chord[k] * 2;  // arpeggio an octave up
            st.root = root;
            st.bass = style_.bass[i] == 'r' ? root : style_.bass[i] == 'o' ? root * 2 : 0.f;
            st.harm = style_.harmony[i];
            st.drum = drums[i];
            steps_.push_back(st);
        }
    }
    echo_.assign((size_t)(3 * stepLen_ * rate_), 0.f);  // echo 3 steps behind
}

void Synth::startStep(const Step& st) {
    cur_ = &st;
    if (st.lead > 0) { lead_.freq = st.lead; lead_.gate = true; lead_.age = 0; }
    else if (st.lead < 0) lead_.gate = false;

    // Harmony hit: short (palm-muted / plucked) or long (let it ring).
    if (st.harm != '.') {
        harm_.env = 1;
        harm_.age = 0;
        const bool longHit = st.harm == 'O';
        harm_.decay = style_.guitar ? (longHit ? 0.6f : 0.06f) : (longHit ? 0.5f : 0.14f);
    }

    if (st.bass > 0) { bass_.freq = st.bass; bass_.gate = true; bass_.age = 0; }

    if (st.drum == 'k') { kick_.age = 0; kick_.env = 1; kick_.phase = 0; }
    if (st.drum == 's') { snare_.age = 0; snare_.env = 1; }
    if (st.drum == 'h') { hat_.age = 0; hat_.env = 1; }
}

// Chords: a fast chip arpeggio, or a distorted power chord (root, fifth, octave).
float Synth::harmony(float dt) {
    harm_.env *= std::exp(-dt / harm_.decay);
    harm_.age += dt;
    if (!style_.guitar) {
        const float f = cur_->chord[(int)(harm_.age * kArpRate) % cur_->chordSize];
        harm_.phase = wrap(harm_.phase + f * dt);
        return pulse(harm_.phase, 0.25f) * harm_.env;
    }
    const float ratios[3] = {1.f, 1.4983f, 2.f};
    float sum = 0;
    for (int i = 0; i < 3; ++i) {
        gtrPhase_[i] = wrap(gtrPhase_[i] + cur_->root * ratios[i] * dt);
        sum += saw(gtrPhase_[i]);
    }
    const float dist = std::tanh(sum * 2.5f);  // overdrive
    // Two low-passes in a row, like a guitar speaker cabinet: no fizz on top.
    const float cab = lowpass(gtrLp2_, lowpass(gtrLp1_, dist, 1600.f, dt), 1600.f, dt);
    return cab * harm_.env;
}

void Synth::nextSample(float& left, float& right) {
    const float dt = 1.f / rate_;

    // Advance the sequencer.
    if (!started_) {
        started_ = true;
        startStep(steps_[0]);
    }
    stepPos_ += dt;
    if (stepPos_ >= stepLen_) {
        stepPos_ -= stepLen_;
        step_ = (step_ + 1) % steps_.size();
        startStep(steps_[step_]);
    }

    // Lead: square, or two slightly detuned saws; soft attack, vibrato on long notes.
    if (lead_.gate) lead_.env += lead_.age < 0.008f ? dt / 0.008f : (0.7f - lead_.env) * dt / 0.2f;
    else lead_.env -= lead_.env * dt / 0.04f;
    if (lead_.env > 1) lead_.env = 1;
    const float vib = lead_.age > 0.15f ? 1 + 0.006f * std::sin(kTwoPi * 6.f * lead_.age) : 1.f;
    lead_.phase = wrap(lead_.phase + lead_.freq * vib * 1.004f * dt);
    lead_.phase2 = wrap(lead_.phase2 + lead_.freq * vib * 0.996f * dt);
    lead_.age += dt;
    const float wave = style_.sawLead ? (saw(lead_.phase) + saw(lead_.phase2)) * 0.5f : pulse(lead_.phase, 0.5f);
    const float lead = lowpass(leadLp_, wave, style_.leadCutoffHz, dt) * lead_.env;

    const float harm = harmony(dt);

    // Bass: short square notes.
    bass_.age += dt;
    if (bass_.age > stepLen_ * 0.6) bass_.gate = false;
    bass_.env += ((bass_.gate ? 1.f : 0.f) - bass_.env) * std::fmin(1.f, dt / 0.004f);
    bass_.phase = wrap(bass_.phase + bass_.freq * dt);
    const float bass = pulse(bass_.phase, 0.5f) * bass_.env;

    // Noise from a 15-bit shift register, like old sound chips.
    const uint16_t bit = (lfsr_ ^ (lfsr_ >> 1)) & 1;
    lfsr_ = (uint16_t)((lfsr_ >> 1) | (bit << 14));
    const float noise = (lfsr_ & 1) ? 1.f : -1.f;

    // Drums.
    float kick = 0, snare = 0, hat = 0;
    if (kick_.env > 0.001f) {
        const float f = 45 + 110 * std::exp(-kick_.age / 0.025f);
        kick_.phase = wrap(kick_.phase + f * dt);
        kick_.env = std::exp(-kick_.age / 0.11f);
        kick = std::sin(kTwoPi * kick_.phase) * kick_.env;
        kick_.age += dt;
    }
    if (snare_.env > 0.001f) {
        snare_.env = std::exp(-snare_.age / 0.08f);
        const float n = lowpass(snareLp_, noise, style_.cutoffHz, dt);  // darker songs get a darker snare
        snare = n * snare_.env * 0.8f + std::sin(kTwoPi * 190 * snare_.age) * std::exp(-snare_.age / 0.04f) * 0.5f;
        snare_.age += dt;
    }
    if (hat_.env > 0.001f) {
        hat_.env = std::exp(-hat_.age / 0.015f);
        hat = noise * hat_.env;
        hat_.age += dt;
    }

    // Electro "pumping": bass and chords dip on every kick.
    const float duck = style_.pump ? 1.f - 0.55f * kick_.env : 1.f;

    // Echo on the lead.
    float& slot = echo_[echoPos_];
    const float echo = slot;
    slot = lead * 0.16f + echo * 0.4f;
    echoPos_ = (echoPos_ + 1) % echo_.size();

    const float center = lead * 0.16f + bass * 0.13f * duck + kick * 0.40f + snare * 0.14f;
    const float harmL = style_.guitar ? 0.16f : 0.09f, harmR = style_.guitar ? 0.13f : 0.06f;
    left = center + harm * harmL * duck + hat * 0.025f + echo * 0.45f;
    right = center + harm * harmR * duck + hat * 0.04f + echo * 0.30f;

    // Overall tone, then volume.
    left = lowpass(lpL_, left, style_.cutoffHz, dt) * volume_;
    right = lowpass(lpR_, right, style_.cutoffHz, dt) * volume_;
}

void Synth::reset() {
    stepPos_ = 0;
    step_ = 0;
    started_ = false;
    cur_ = nullptr;
    lead_ = harm_ = bass_ = Voice();
    for (float& p : gtrPhase_) p = 0;
    kick_ = snare_ = hat_ = Drum();
    lfsr_ = 1;
    std::fill(echo_.begin(), echo_.end(), 0.f);
    echoPos_ = 0;
    leadLp_ = gtrLp1_ = gtrLp2_ = snareLp_ = lpL_ = lpR_ = 0;
}

void Synth::render(int16_t* stereo, int frames) {
    for (int i = 0; i < frames; ++i) {
        float l, r;
        nextSample(l, r);
        // Soft limit: never clips.
        stereo[2 * i] = (int16_t)(std::tanh(l * 1.2f) * 0.85f * 32767);
        stereo[2 * i + 1] = (int16_t)(std::tanh(r * 1.2f) * 0.85f * 32767);
    }
}

Playlist::Playlist(const std::vector<const Song*>& songs, int sampleRate) : rate_(sampleRate) {
    synths_.reserve(songs.size());
    for (const Song* s : songs) {
        synths_.emplace_back(*s, sampleRate);
        lengths_.push_back((long)(songSeconds(*s) * kLoopsPerSong * sampleRate));
    }
}

void Playlist::start(int index) {
    cur_ = index;
    played_ = 0;
    synths_[cur_].reset();
}

void Playlist::render(int16_t* stereo, int frames) {
    const long fade = (long)(kFadeSeconds * rate_);
    while (frames > 0 && !synths_.empty()) {
        const long left = lengths_[cur_] - played_;
        const int n = (int)std::min<long>(frames, left);
        synths_[cur_].render(stereo, n);
        // Fade out over the last seconds of the song's turn.
        // Fade out over the last seconds of the song's turn; volume applies throughout.
        for (int i = 0; i < n; ++i) {
            const long remaining = left - i;
            const float gain = volume_ * (remaining < fade ? (float)remaining / fade : 1.0f);
            if (gain == 1.0f) continue;
            stereo[2 * i] = (int16_t)(stereo[2 * i] * gain);
            stereo[2 * i + 1] = (int16_t)(stereo[2 * i + 1] * gain);
        }
        played_ += n;
        stereo += 2 * n;
        frames -= n;
        if (played_ >= lengths_[cur_]) start((cur_ + 1) % (int)synths_.size());
    }
}
