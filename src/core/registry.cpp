#include "core/registry.hpp"
#include <cmath>
#include "core/orient.hpp"

namespace {
constexpr float kActive = 0.5f;   // stick/trigger level that counts as "in use"
constexpr float kRelease = 0.3f;  // must drop below this before it counts again

float len(Vec2 v) { return v.x * v.x + v.y * v.y; }

// True when the user just did something with this device:
// a new button press, or a stick/trigger pushed past the "in use" level.
// The armed flags keep a stick that hovers around the level from firing again and again.
bool isActivity(DeviceState& d, const Snapshot& now, uint32_t pressed) {
    const float level[4] = {std::sqrt(len(now.stickL)), std::sqrt(len(now.stickR)), now.triggerL, now.triggerR};
    bool active = pressed != 0;
    for (int i = 0; i < 4; ++i) {
        if (d.armed[i] && level[i] >= kActive) { d.armed[i] = false; active = true; }
        else if (level[i] < kRelease) d.armed[i] = true;
    }
    return active;
}

void clearStats(DeviceState& d) {
    d.stickL.reset(); d.stickR.reset();
    d.triggerL.reset(); d.triggerR.reset();
    d.rate.reset();
    d.touchCover.clear();
    d.orientRefSet = false;
    d.pressedEver = 0;
    d.volMin = d.volMax = -1;
    for (auto& c : d.pressCount) c = 0;
}
}  // namespace

void Registry::update(const Snapshot in[], int n, double now) {
    if (n > kRegistryDevices) n = kRegistryDevices;
    for (int i = 0; i < n; ++i) {
        DeviceState& d = dev_[i];
        const Snapshot& s = in[i];
        const bool wasConnected = d.snap.connected;
        const uint32_t prevButtons = wasConnected ? d.snap.buttons : 0;
        // Another kind of controller on this slot (even after a reconnect): start fresh.
        const bool kindChanged = d.everSeen && s.connected && d.lastKind != s.kind;
        d.snap = s;
        if (!s.connected) {
            d.rumbling = false;
            d.lastTouch = TouchPoint{};
            continue;
        }
        if (!wasConnected) { d.connectedAt = now; d.lastSeq = s.sampleSeq - 1; }
        if (kindChanged) { clearStats(d); d.lastSeq = s.sampleSeq - 1; }
        if (!wasConnected) d.orientRefSet = false;  // new pose reference after a reconnect
        d.everSeen = true;
        d.lastKind = s.kind;
        if (d.rumbling && now - d.rumbleStart >= rumbleLength(d.rumblePattern)) d.rumbling = false;

        // Several samples may arrive per frame; count them all.
        uint32_t samples = s.sampleSeq - d.lastSeq;
        if (!d.rate.total() && samples == 0) samples = 1;
        if (samples == 0) continue;
        if (samples > 64) samples = 1;  // counter jumped: not a real batch
        d.lastSeq = s.sampleSeq;
        d.rate.tick(now, (int)samples);

        uint32_t pressed = (s.buttons & ~prevButtons) | s.pressedSince;
        if (isActivity(d, s, pressed)) select(i);
        for (int b = 0; b < kBtnCount; ++b)
            if (pressed & (1u << b)) ++d.pressCount[b];
        d.pressedEver |= s.buttons | pressed;
        d.triggerL.add(s.triggerL, s.buttons & BtnL);
        d.triggerR.add(s.triggerR, s.buttons & BtnR);
        if (s.volume >= 0) {
            if (d.volMin < 0 || s.volume < d.volMin) d.volMin = s.volume;
            if (s.volume > d.volMax) d.volMax = s.volume;
        }
        const TouchPoint& t = s.touch[0];
        if (s.hasTouch && t.valid) {
            if (d.lastTouch.valid) d.touchCover.stroke(d.lastTouch.x, d.lastTouch.y, t.x, t.y);
            else d.touchCover.mark(t.x, t.y);
        }
        d.lastTouch = s.hasTouch ? t : TouchPoint{};
        if (s.hasOrient && !d.orientRefSet) recenter(i);  // first pose counts as straight
        d.stickL.add(s.stickL);
        d.stickR.add(s.stickR);
    }
    fixSelection();
}

int Registry::count() const {
    int c = 0;
    for (auto& d : dev_) if (d.snap.connected) ++c;
    return c;
}

// The selected device stays on screen even when it disconnects ("Disconnected"),
// so a dropout is visible. Only a never-seen slot gives way to a connected device.
void Registry::fixSelection() {
    dev_[sel_].rumbling = dev_[sel_].rumbling && dev_[sel_].snap.connected;
    if (dev_[sel_].everSeen || dev_[sel_].snap.connected) return;
    for (int j = 0; j < kRegistryDevices; ++j)
        if (dev_[j].snap.connected) { sel_ = j; return; }
}

void Registry::select(int i) {
    if (i < 0 || i >= kRegistryDevices || !dev_[i].snap.connected || i == sel_) return;
    dev_[sel_].rumbling = false;  // rumble belongs to the device on screen
    sel_ = i;
}

void Registry::resetStats(int i) {
    clearStats(dev_[i]);
    dev_[i].lastSeq = dev_[i].snap.sampleSeq - 1;
}

void Registry::setRumble(int i, bool on, double now, RumblePattern p) {
    if (i < 0 || i >= kRegistryDevices) return;
    DeviceState& d = dev_[i];
    if (on && !d.snap.connected) return;
    d.rumbling = on;
    d.rumblePattern = p;
    d.rumbleStart = now;
}

bool Registry::motorOn(int i, double now) const {
    if (i < 0 || i >= kRegistryDevices || !dev_[i].rumbling) return false;
    return rumbleMotorOn(dev_[i].rumblePattern, now - dev_[i].rumbleStart);
}

void Registry::stopAllRumble() {
    for (auto& d : dev_) d.rumbling = false;
}

void Registry::recenter(int i) {
    DeviceState& d = dev_[i];
    d.orientRef = d.snap.orient;
    d.orientRefSet = d.snap.hasOrient;
}

Mat3 shownOrientation(const DeviceState& d) {
    const Snapshot& s = d.snap;
    if (s.hasOrient && d.orientRefSet) return orthonormalized(relativeTo(d.orientRef, s.orient));
    if (s.hasAccel) return tiltFromGravity(s.accel);
    return Mat3{};
}
