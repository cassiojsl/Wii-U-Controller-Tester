#pragma once
#include "core/rumble.hpp"
#include "core/snapshot.hpp"
#include "core/stats.hpp"
#include "core/touch.hpp"

constexpr int kRegistryDevices = 9;  // must match input::kMaxDevices

struct DeviceState {
    Snapshot snap;
    StickStats stickL, stickR;
    TriggerStats triggerL, triggerR;
    RateCounter rate;
    TouchCoverage touchCover;
    TouchPoint lastTouch;  // previous sample of the current stroke (valid = finger down)
    Mat3 orientRef;        // "straight" pose for the 3D view
    bool orientRefSet = false;
    uint32_t pressedEver = 0;
    uint32_t pressCount[kBtnCount] = {};
    int volMin = -1, volMax = -1;  // volume slider range seen (-1 = none yet)
    bool rumbling = false;
    RumblePattern rumblePattern = RumblePattern::Long;
    double rumbleStart = 0;
    double connectedAt = 0;  // time of the last connect
    uint32_t lastSeq = 0;
    bool everSeen = false;
    DeviceKind lastKind = DeviceKind::Unknown;
    // Sticks/triggers must return near rest before they can select the device again.
    bool armed[4] = {true, true, true, true};  // stickL, stickR, triggerL, triggerR
};

// Pose for the 3D view: turn since the last recenter, or tilt from gravity
// when the controller has no orientation sensor.
Mat3 shownOrientation(const DeviceState& d);

class Registry {
public:
    void update(const Snapshot in[], int n, double now);
    const DeviceState& device(int i) const { return dev_[i]; }
    int count() const;                 // connected devices
    int selectedIndex() const { return sel_; }  // device shown on screen (may be disconnected)
    void select(int i);                          // ignored if not connected
    void resetStats(int i);
    void setRumble(int i, bool on, double now, RumblePattern p = RumblePattern::Long);
    bool rumbling(int i) const { return dev_[i].rumbling; }
    RumblePattern rumblePattern(int i) const { return dev_[i].rumblePattern; }
    bool motorOn(int i, double now) const;  // motor state right now for the running pattern
    void stopAllRumble();  // e.g. when the HOME menu opens
    void recenter(int i);  // the current pose becomes "straight" in the 3D view
private:
    void fixSelection();
    DeviceState dev_[kRegistryDevices];
    int sel_ = 0;
};
