#include "core/leds.hpp"

// Device 1..4 are the Wii Remote family / Pro on KPAD channels 0..3 (see platform/input.hpp).
int ledChannel(int device) { return device >= 1 && device <= 4 ? device - 1 : -1; }

uint8_t playerLed(int chan) { return chan >= 0 ? (uint8_t)(1u << chan) : 0; }

uint8_t ledsToShow(int chan, uint8_t testMask, bool testing) { return testing ? testMask : playerLed(chan); }

bool hasRemoteSpeaker(DeviceKind k) {
    return k == DeviceKind::WiiRemote || k == DeviceKind::WiiRemotePlus ||
           k == DeviceKind::WiiRemoteNunchuk || k == DeviceKind::WiiRemoteClassic;
}

bool hasLeds(DeviceKind k) { return hasRemoteSpeaker(k) || k == DeviceKind::ProController; }
