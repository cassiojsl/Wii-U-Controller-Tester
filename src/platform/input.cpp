#include <nsysccr/cdc.h>
#include "platform/input.hpp"
#include "platform/input_internal.hpp"

namespace input {
void init() { vpadInit(); kpadInit(); gcInit(); }

void shutdown() { vpadShutdown(); kpadShutdown(); gcShutdown(); }

void poll(Snapshot out[kMaxDevices]) {
    vpadPoll(out[0]);
    vpadTick();
    for (int i = 0; i < kKpadDevices; ++i) kpadPoll(i, out[kFirstKpad + i]);
    for (int i = 0; i < kGcDevices; ++i) gcPoll(i, out[kFirstGc + i]);
}

void rumble(int device, bool on) {
    if (device == 0) vpadRumble(on);
    else if (device >= kFirstKpad && device < kFirstGc) kpadRumble(device - kFirstKpad, on);
    else if (device >= kFirstGc && device < kMaxDevices) gcRumble(device - kFirstGc, on);
}

void setMotionPlus(int device, bool wanted) {
    if (device >= kFirstKpad && device < kFirstGc) kpadMotionPlus(device - kFirstKpad, wanted);
}

void setSensorBar(bool on) { vpadSensorBar(on); }

GamePadInfo readGamePadInfo() {
    GamePadInfo info;
    const CCRCDCDestination drc = CCR_CDC_DESTINATION_DRC0;
    CCRCDCSoftwareVersion ver{};
    CCRCDCSysInfo sys{};
    CCRCDCMacAddress mac{};
    if (CCRCDCSoftwareGetVersion(drc, &ver) != 0) return info;  // no GamePad answer: leave ok = false
    info.ok = true;
    info.firmware = ver.runningVersion;
    info.firmwareSlot = ver.activeVersion;
    if (CCRCDCSysGetInfo(drc, &sys) == 0) {
        info.board = (int)sys.boardVersion;
        info.chip = (int)sys.chipVersion;
        info.uic = sys.umiVersion;
    }
    if (CCRCDCGetMacAddress(drc, &mac) == 0)
        for (int i = 0; i < 6; ++i) info.mac[i] = mac.address[i];
    return info;
}

void setLeds(int device, uint8_t mask) {
    if (device >= kFirstKpad && device < kFirstGc) kpadLeds(device - kFirstKpad, mask);
}
}  // namespace input
