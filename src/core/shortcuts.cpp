#include "core/shortcuts.hpp"

Shortcuts::Result Shortcuts::update(uint32_t held, double now) {
    Result r;
    const uint32_t pressed = held & ~prev_;
    prev_ = held;

    combo_ = (held & BtnB) != 0;
    if (combo_ && (pressed & BtnRight)) r.tabStep = 1;
    if (combo_ && (pressed & BtnLeft)) r.tabStep = -1;

    if (!(held & BtnHome)) {
        homeSince_ = -1;
        exited_ = false;
    } else if (homeSince_ < 0) {
        homeSince_ = now;
    } else if (!exited_ && now - homeSince_ >= kExitDelay + kExitSeconds) {
        exited_ = true;
        r.exit = true;
    }
    return r;
}

bool Shortcuts::exitShown(double now) const { return homeSince_ >= 0 && now - homeSince_ >= kExitDelay; }

float Shortcuts::exitProgress(double now) const {
    if (!exitShown(now)) return 0.f;
    const double p = (now - homeSince_ - kExitDelay) / kExitSeconds;
    return p >= 1 ? 1.f : (float)p;
}

uint32_t shortcutButtons(DeviceKind kind, uint32_t held, bool homeMenuOn) {
    if (kind == DeviceKind::GameCube) {
        uint32_t out = held & (BtnB | BtnLeft | BtnRight);
        if (held & BtnPlus) out |= BtnHome;  // START
        return out;
    }
    return homeMenuOn ? held & ~(uint32_t)BtnHome : held;
}
