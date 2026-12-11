#include "core/gamepad_info.hpp"
#include <cstdio>

std::string firmwareText(uint32_t version) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%08X", (unsigned)version);
    return buf;
}

std::string chipName(int chip) {
    switch (chip) {
    case 0x10: return "TS";
    case 0x20: return "ES1";
    case 0x30: return "ES2";
    case 0x40: return "ES3";
    case 0x41: return "MS01";
    }
    char buf[16];
    std::snprintf(buf, sizeof buf, "0x%02X", (unsigned)chip);
    return buf;
}

std::string boardName(int board) {
    static const char* const kNames[] = {"DK1", "DK1/DK2", "DP1", "DP2", "DK3", "DK4", "DP3", "DK5",
                                         "DP4", "DKMP", "DP5", "MASS", "DKMP2", "DRC-I", "DKTVMP"};
    if (board >= 0 && board < (int)(sizeof kNames / sizeof kNames[0])) return kNames[board];
    return std::to_string(board);
}

std::string macText(const uint8_t mac[6]) {
    char buf[20];
    std::snprintf(buf, sizeof buf, "%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    return buf;
}
