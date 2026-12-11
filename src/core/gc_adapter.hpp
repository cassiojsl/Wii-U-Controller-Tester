#pragma once
#include <cstdint>
#include "core/snapshot.hpp"

// GameCube controllers through the official USB adapter (the Wii U / Switch one).
// The adapter sends 37-byte reports: an id byte, then 9 bytes for each of its 4 ports.
constexpr uint16_t kGcAdapterVid = 0x057E, kGcAdapterPid = 0x0337;
constexpr int kGcPorts = 4, kGcReportSize = 37;
constexpr uint8_t kGcReportId = 0x21;
constexpr uint8_t kGcStartCommand = 0x13;  // sent once so the adapter starts reporting

// Reads one port of an input report into `s`. Returns false if the report is not valid.
bool parseGcReport(const uint8_t* report, int len, int port, Snapshot& s);

// Fills the 5-byte rumble command: bit i of `ports` turns port i's motor on.
void gcRumbleCommand(uint8_t out[5], unsigned ports);
