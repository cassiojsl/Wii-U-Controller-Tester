#pragma once
#include <cstdint>
#include <string>

// GamePad hardware and firmware details, read once from the GamePad's controller chip.
struct GamePadInfo {
    bool ok = false;           // read succeeded
    uint32_t firmware = 0;     // running firmware version
    uint32_t firmwareSlot = 0; // version stored in the active firmware slot
    int board = -1;            // board revision (11 = retail)
    int chip = -1;             // chip revision
    uint32_t uic = 0;          // UIC (power/input chip) firmware version
    uint8_t mac[6] = {};
};

std::string firmwareText(uint32_t version);
std::string chipName(int chip);
std::string boardName(int board);
std::string macText(const uint8_t mac[6]);
