#pragma once
#include <cstdint>

// GamePad camera. On only while its tab is open.
namespace camera {
enum class State { Off, Starting, Live, Failed };
constexpr int kOutW = 320, kOutH = 240;  // picture size handed to the screen (half the camera's)

void setActive(bool on);
State state();
int lastError();                // library error code once Failed
bool takeFrame(uint8_t* rgba);  // kOutW * kOutH RGBA pixels; true when a new picture was written
}
