#pragma once
#include <cstdint>
#include <vector>

// Speaker test of the GamePad: which side plays, and the test sounds.
enum class SoundSide { Left, Right, Both };
enum class Tone { Beep, Sweep };

// Volume (0..1) sent to each GamePad speaker.
struct ChannelGains {
    float drcL = 0, drcR = 0;
};

ChannelGains soundGains(SoundSide side);

// One loop of a mono test sound.
// Beep: 0.2 s of 880 Hz, then 0.2 s of silence.
// Sweep: 4 s rising from 100 Hz to 10 kHz; crackles or buzz = a bad speaker.
std::vector<int16_t> makeTone(Tone tone, int sampleRate);

// Soft blip played when moving around the app: 35 ms, gliding down, fading out.
std::vector<int16_t> makeClick(int sampleRate);

// Background music never plays over the speaker test or the HOME menu.
bool musicShouldPlay(bool enabled, bool soundTabOpen, bool foreground);
