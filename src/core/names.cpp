#include "core/names.hpp"
#include "core/i18n.hpp"

const char* btnName(uint32_t btn) {
    static const char* names[kBtnCount] = {
        "A", "B", "X", "Y", "L", "R", "ZL", "ZR", "+", "-", "HOME",
        nullptr, nullptr, nullptr, nullptr, "1", "2", "C", "Z", "L3", "R3", "TV",
    };
    // D-pad directions are translated; the rest are printed on the controller.
    if (btn == BtnUp) return tr(S_Up);
    if (btn == BtnDown) return tr(S_Down);
    if (btn == BtnLeft) return tr(S_Left);
    if (btn == BtnRight) return tr(S_Right);
    for (int b = 0; b < kBtnCount; ++b)
        if (btn == (1u << b)) return names[b];
    return "?";
}

const char* btnNameFor(DeviceKind kind, uint32_t btn) {
    if (kind == DeviceKind::GameCube && btn == BtnPlus) return "START";
    return btnName(btn);
}

const char* kindName(DeviceKind kind) {
    switch (kind) {
        case DeviceKind::GamePad: return "GamePad";
        case DeviceKind::ProController: return "Pro Controller";
        case DeviceKind::WiiRemote: return "Wii Remote";
        case DeviceKind::WiiRemotePlus: return "Wii Remote Plus";
        case DeviceKind::WiiRemoteNunchuk: return "Wii Remote + Nunchuk";
        case DeviceKind::WiiRemoteClassic: return "Classic Controller";
        case DeviceKind::GameCube: return "GameCube Controller";
        default: return tr(S_Unknown);
    }
}
