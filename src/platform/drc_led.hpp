#pragma once

// GamePad HOME button LED, through the system's (undocumented) LED calls.
// Experimental: the pattern numbers are not documented, so the test lets you try a few.
namespace drc_led {
void set(int pattern);  // -1 = off; changes are sent only when the pattern changes
void shutdown();        // turns the LED off
}  // namespace drc_led
