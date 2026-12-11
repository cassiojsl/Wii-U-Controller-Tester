#pragma once
#include "core/mic_level.hpp"

// GamePad microphone. Opened only while it is being tested.
namespace mic {
void setActive(bool on);
bool read(MicLevel& out);  // loudness of the samples since the last read; false if the mic is not open
void shutdown();
}
