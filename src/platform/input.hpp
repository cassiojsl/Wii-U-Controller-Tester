#pragma once
#include "core/gamepad_info.hpp"
#include "core/snapshot.hpp"

// Wii U input backends. Device 0 = GamePad (VPAD), 1..4 = Wii Remote family / Pro (KPAD
// channels 0..3), 5..8 = GameCube controllers (ports 1..4 of the USB adapter).
namespace input {
constexpr int kFirstKpad = 1, kKpadDevices = 4;
constexpr int kFirstGc = 5, kGcDevices = 4;
constexpr int kMaxDevices = kFirstGc + kGcDevices;
void init();
void shutdown();                 // stops all rumble motors
void poll(Snapshot out[kMaxDevices]);  // `out` must persist between calls (previous sample is kept when no new one arrives)
void rumble(int device, bool on);
void setLeds(int device, uint8_t mask);
void setMotionPlus(int device, bool wanted);  // Wii Remote: MotionPlus on for the motion test
void setSensorBar(bool on);
GamePadInfo readGamePadInfo();               // firmware and hardware details of the GamePad                   // the GamePad's infrared sensor bar, for Wii Remote pointing  // Wii Remote family / Pro only; bit 0 = LED 1
}  // namespace input
