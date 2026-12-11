#include "core/nav.hpp"
#include "core/i18n.hpp"

namespace {
constexpr float kBarX = 16, kBarY = 64, kBarW = 1248, kTabH = 40, kGap = 6;

bool hasSticks(DeviceKind k) {
    return k == DeviceKind::GamePad || k == DeviceKind::ProController ||
           k == DeviceKind::WiiRemoteNunchuk || k == DeviceKind::WiiRemoteClassic || k == DeviceKind::GameCube;
}
// Every Wii Remote (whatever is plugged in) has motion sensing and the IR camera.
bool isWiiRemote(DeviceKind k) {
    return k == DeviceKind::WiiRemote || k == DeviceKind::WiiRemotePlus ||
           k == DeviceKind::WiiRemoteNunchuk || k == DeviceKind::WiiRemoteClassic;
}
}  // namespace

const char* tabName(int tab) {
    return (tab >= 0 && tab < kTabCount) ? tr((Str)(S_TabButtons + tab)) : nullptr;
}

bool tabAvailable(int tab, DeviceKind k) {
    if (k == DeviceKind::Unknown) return tab >= 0 && tab < kTabCount;
    switch (tab) {
        case TabButtons: case TabBatteryRumble: case TabStats: return true;
        case TabSticks: return hasSticks(k);
        case TabMotion: case TabPointer: return k == DeviceKind::GamePad || isWiiRemote(k);
        case TabCamera: return k == DeviceKind::GamePad;
        case TabSound: return k == DeviceKind::GamePad || isWiiRemote(k);  // TV/GamePad speakers + mic, or the remote speaker
        default: return false;
    }
}

bool systemHomeMenu(int tab) { return tab != TabButtons; }

int tabFor(int tab, DeviceKind k) { return tabAvailable(tab, k) ? tab : TabButtons; }

int stepTab(int tab, int dir, DeviceKind k) {
    for (int i = 1; i <= kTabCount; ++i) {
        int t = ((tab + dir * i) % kTabCount + kTabCount) % kTabCount;
        if (tabAvailable(t, k)) return t;
    }
    return tab;
}

SDL_FRectLite tabRect(int tab, DeviceKind k) {
    if (!tabAvailable(tab, k)) return {0, 0, 0, 0};
    int count = 0, slot = 0;
    for (int t = 0; t < kTabCount; ++t)
        if (tabAvailable(t, k)) { if (t < tab) ++slot; ++count; }
    const float w = (kBarW - kGap * (count - 1)) / count;
    const bool last = slot == count - 1;  // ends exactly at the bar's right edge
    const float x = kBarX + slot * (w + kGap);
    return {x, kBarY, last ? kBarX + kBarW - x : w, kTabH};
}

bool hit(SDL_FRectLite r, float x, float y) {
    return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
}

int tabAt(float x, float y, DeviceKind k) {
    for (int i = 0; i < kTabCount; ++i)
        if (hit(tabRect(i, k), x, y)) return i;
    return -1;
}

