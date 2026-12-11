#pragma once

// Test beep on the speaker inside a Wii Remote.
namespace remote_speaker {
void init();
void play(int chan);  // KPAD channel 0..3 to beep on, or -1 for silence. Same value again = no change.
void shutdown();
}
