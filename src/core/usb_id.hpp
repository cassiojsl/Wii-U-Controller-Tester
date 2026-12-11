#pragma once
#include <cstdint>

// True if a USB vendor/product id pair is the wanted one. The Wii U's HID library has been seen
// handing the ids over with their bytes swapped (054C:0268 arrives as 4C05:6802), so both
// orders count, as long as both numbers use the same one.
inline bool usbIdMatches(uint16_t vid, uint16_t pid, uint16_t wantVid, uint16_t wantPid) {
    auto swap = [](uint16_t v) { return (uint16_t)((v << 8) | (v >> 8)); };
    return (vid == wantVid && pid == wantPid) || (vid == swap(wantVid) && pid == swap(wantPid));
}
