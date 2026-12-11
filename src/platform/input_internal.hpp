#pragma once
#include "core/snapshot.hpp"
namespace input {
void vpadInit();
void vpadPoll(Snapshot& s);
void vpadRumble(bool on);
void vpadTick();
void vpadShutdown();
void kpadInit();
void kpadPoll(int chan, Snapshot& s);  // chan 0..3
void kpadRumble(int chan, bool on);
void kpadLeds(int chan, uint8_t mask);
void kpadMotionPlus(int chan, bool wanted);
void vpadSensorBar(bool on);
void kpadShutdown();
void gcInit();
void gcPoll(int port, Snapshot& s);  // port 0..3 of the USB GameCube adapter
void gcRumble(int port, bool on);
void gcShutdown();
}
