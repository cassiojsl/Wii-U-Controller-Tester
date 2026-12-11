#pragma once
#include "core/sound_test.hpp"

// Sound output. Music goes to the TV and the GamePad through SDL; the
// speaker test uses its own console voice so each speaker can play alone.
namespace audio {
bool init();
void setMusic(bool play);
void setOutput(bool on);  // SDL output running: off while the HOME menu is open
void click();             // soft navigation blip
// Starts, changes or stops the test sound. Same values again = no change.
void setTest(bool playing, Tone tone, ChannelGains gains);
void silence();  // stop everything now (HOME menu)
void shutdown();
}
