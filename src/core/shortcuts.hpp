#pragma once
#include <cstdint>
#include "core/snapshot.hpp"

// Controller shortcuts that work on every controller (they all have B and a D-pad):
//  - hold B, then press Right/Left on the D-pad: next/previous tab;
//  - on the Buttons tab, hold HOME: after kExitDelay a pop-up counts kExitSeconds, then the app exits. HOME is under test
//    there, so the Wii U HOME menu is off. On other tabs HOME opens the HOME menu.
// The buttons the shortcuts should see for this controller. HOME is left out while the
// HOME menu takes it. A GameCube controller has no HOME: holding START exits on any tab.
uint32_t shortcutButtons(DeviceKind kind, uint32_t held, bool homeMenuOn);

class Shortcuts {
public:
    static constexpr double kExitDelay = 1.0;    // a quick HOME press (a button test) shows nothing
    static constexpr double kExitSeconds = 2.0;  // countdown shown in the pop-up
    struct Result {
        int tabStep = 0;    // -1, 0 or +1
        bool exit = false;  // true once, when the HOME hold completes
    };
    Result update(uint32_t held, double now);  // held: Btn bits of the controller in use
    bool comboHeld() const { return combo_; }
    bool exitShown(double now) const;          // the exit pop-up is up
    float exitProgress(double now) const;      // 0..1 of the pop-up countdown
private:
    uint32_t prev_ = 0;
    bool combo_ = false;
    double homeSince_ = -1;  // -1: HOME not held
    bool exited_ = false;
};
