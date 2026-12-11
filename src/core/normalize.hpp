#pragma once
#include <cstdint>
#include "core/snapshot.hpp"

// Pure conversions from raw wut values (mirrored from wut headers) to unified types.
uint32_t mapVpadButtons(uint32_t raw);
uint32_t mapKpadCore(uint32_t raw);
uint32_t mapKpadNunchuk(uint32_t coreRaw, uint32_t nunchukRaw);
uint32_t mapKpadClassic(uint32_t raw);
uint32_t mapKpadPro(uint32_t raw);
DeviceKind kindFromExtension(uint8_t wpadExt, bool hasMotionPlus);
// MotionPlus mode for a Wii Remote (WPAD_MPLS_MODE_*): 0 = off, 4 = MotionPlus only,
// 5 = with Nunchuk, 7 = with Classic. Kept off unless `wanted`, because a MotionPlus in
// "only" mode hides an extension plugged in later.
int motionPlusMode(uint8_t ext, bool wanted);
Vec2 clampStick(float x, float y);
int batteryFromWpad(uint8_t level);  // WPADInfo.batteryLevel 0..4
int batteryFromVpad(uint8_t level);  // VPADStatus.battery 0..5 as is; 6 (charging) gives -1
bool vpadCharging(uint8_t level);    // the GamePad is on its charger
bool probeMeansDisconnected(int32_t wpadError);  // only WPAD_ERROR_NO_CONTROLLER (-1)
float finiteOr0(float v);  // NaN/inf -> 0, so bad sensor data never reaches the screen
Vec3 finiteOr0(Vec3 v);
