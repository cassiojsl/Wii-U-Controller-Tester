#pragma once
#include <cstdint>
#include "core/snapshot.hpp"

// Player LEDs on the Wii Remote family and the Pro Controller. Bit 0 = LED 1.
int ledChannel(int device);   // KPAD channel 0..3 of a device index (1..4), or -1
uint8_t playerLed(int chan);  // the LED the console lights for this channel
// LEDs to light: the test pattern while testing, otherwise the normal player LED.
uint8_t ledsToShow(int chan, uint8_t testMask, bool testing);

bool hasLeds(DeviceKind k);
bool hasRemoteSpeaker(DeviceKind k);  // the small speaker inside a Wii Remote
