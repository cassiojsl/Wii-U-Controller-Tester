#pragma once

// Rumble patterns offered in the Battery tab.
enum class RumblePattern { Short, Long, Pulse };

// Total length of a pattern, in seconds.
double rumbleLength(RumblePattern p);

// Whether the motor should be on `t` seconds after the pattern started.
bool rumbleMotorOn(RumblePattern p, double t);
