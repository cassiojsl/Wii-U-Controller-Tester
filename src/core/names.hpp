#pragma once
#include <cstdint>
#include "core/snapshot.hpp"

// Display names for buttons and controllers (in the current UI language).
const char* btnName(uint32_t btn);  // one Btn bit; "?" otherwise
// Button name as printed on that controller (GameCube Start sits on the + bit).
const char* btnNameFor(DeviceKind kind, uint32_t btn);
const char* kindName(DeviceKind kind);
