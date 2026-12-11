// GameCube controllers through the USB GameCube adapter, read with the Wii U HID library.
// The adapter is read in the background: each finished read stores the newest report and
// starts the next one. gcPoll() then copies what arrived since the last frame.
#include <malloc.h>
#include <mutex>
#include <nsyshid/hid.h>
#include "core/gc_adapter.hpp"
#include "core/usb_id.hpp"
#include "platform/input_internal.hpp"

namespace input {
namespace {
HIDClient g_client;
std::mutex g_lock;
uint32_t g_handle = 0;          // 0 = no adapter
bool g_attached = false;
uint8_t* g_readBuf = nullptr;   // HID buffers must be 64-byte aligned
uint8_t* g_writeBuf = nullptr;
bool g_writing = false;         // a write is in flight
bool g_rumbleDirty = false;     // rumble changed while a write was in flight

Snapshot g_port[kGcPorts];      // newest state of each port
uint32_t g_pressed[kGcPorts];   // buttons pressed since the last poll (catches quick taps)
uint32_t g_reports = 0;         // reports received
unsigned g_rumble = 0;          // bit i: port i motor on

void startRead();
void sendRumble();

void writeDone(uint32_t, int32_t, uint8_t*, uint32_t, void*) {
    std::lock_guard<std::mutex> l(g_lock);
    g_writing = false;
    if (g_rumbleDirty && g_attached) sendRumble();
}

// Must hold g_lock.
void write(const uint8_t* data, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) g_writeBuf[i] = data[i];
    g_writing = true;
    if (HIDWrite(g_handle, g_writeBuf, len, writeDone, nullptr) < 0) g_writing = false;
}

// Must hold g_lock.
void sendRumble() {
    if (g_writing) { g_rumbleDirty = true; return; }
    g_rumbleDirty = false;
    uint8_t cmd[5];
    gcRumbleCommand(cmd, g_rumble);
    write(cmd, sizeof cmd);
}

void readDone(uint32_t, int32_t error, uint8_t* buf, uint32_t bytes, void*) {
    std::lock_guard<std::mutex> l(g_lock);
    if (!g_attached) return;
    if (error == 0) {
        for (int p = 0; p < kGcPorts; ++p) {
            const uint32_t before = g_port[p].connected ? g_port[p].buttons : 0;
            if (parseGcReport(buf, (int)bytes, p, g_port[p])) g_pressed[p] |= g_port[p].buttons & ~before;
        }
        ++g_reports;
    }
    startRead();
}

// Must hold g_lock.
void startRead() {
    if (HIDRead(g_handle, g_readBuf, kGcReportSize, readDone, nullptr) < 0) g_attached = false;
}

int32_t onAttach(HIDClient*, HIDDevice* dev, HIDAttachEvent event) {
    if (!usbIdMatches(dev->vid, dev->pid, kGcAdapterVid, kGcAdapterPid)) return 0;  // not ours
    std::lock_guard<std::mutex> l(g_lock);
    if (event == HID_DEVICE_ATTACH) {
        if (g_attached) return 0;  // one adapter is enough
        g_handle = dev->handle;
        g_attached = true;
        g_writing = false;
        const uint8_t start = kGcStartCommand;
        write(&start, 1);
        startRead();
        return 1;  // keep the device
    }
    if (dev->handle == g_handle) {
        g_attached = false;
        g_handle = 0;
        for (auto& s : g_port) s = Snapshot();
    }
    return 0;
}
}  // namespace

void gcInit() {
    g_readBuf = (uint8_t*)memalign(64, 64);
    g_writeBuf = (uint8_t*)memalign(64, 64);
    HIDSetup();
    HIDAddClient(&g_client, onAttach);
}

void gcPoll(int port, Snapshot& s) {
    std::lock_guard<std::mutex> l(g_lock);
    const uint32_t seq = s.sampleSeq;
    if (!g_attached || !g_port[port].connected) {
        s = Snapshot();
        s.sampleSeq = seq;
        g_pressed[port] = 0;
        return;
    }
    s = g_port[port];
    s.pressedSince = g_pressed[port];
    g_pressed[port] = 0;
    s.sampleSeq = g_reports;
}

void gcRumble(int port, bool on) {
    std::lock_guard<std::mutex> l(g_lock);
    const unsigned next = on ? (g_rumble | 1u << port) : (g_rumble & ~(1u << port));
    if (next == g_rumble) return;
    g_rumble = next;
    if (g_attached) sendRumble();
}

void gcShutdown() {
    {
        std::lock_guard<std::mutex> l(g_lock);
        g_rumble = 0;
        if (g_attached) sendRumble();
        g_attached = false;  // reads stop at their next callback
    }
    HIDDelClient(&g_client);
    HIDTeardown();
}
}  // namespace input
