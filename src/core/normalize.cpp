#include "core/normalize.hpp"
#include <cmath>

namespace {
struct Map { uint32_t raw, btn; };
template <size_t N> uint32_t apply(const Map (&m)[N], uint32_t raw) {
    uint32_t out = 0;
    for (auto& e : m) if (raw & e.raw) out |= e.btn;
    return out;
}
}  // namespace

uint32_t mapVpadButtons(uint32_t raw) {
    static const Map m[] = {
        {0x8000, BtnA}, {0x4000, BtnB}, {0x2000, BtnX}, {0x1000, BtnY},
        {0x0800, BtnLeft}, {0x0400, BtnRight}, {0x0200, BtnUp}, {0x0100, BtnDown},
        {0x0080, BtnZL}, {0x0040, BtnZR}, {0x0020, BtnL}, {0x0010, BtnR},
        {0x0008, BtnPlus}, {0x0004, BtnMinus}, {0x0002, BtnHome},
        {0x00020000, BtnStickR}, {0x00040000, BtnStickL}, {0x00010000, BtnTv}
    };
    return apply(m, raw);
}

uint32_t mapKpadCore(uint32_t raw) {
    static const Map m[] = {
        {0x0001, BtnLeft}, {0x0002, BtnRight}, {0x0004, BtnDown}, {0x0008, BtnUp},
        {0x0010, BtnPlus}, {0x0100, BtnTwo}, {0x0200, BtnOne}, {0x0400, BtnB},
        {0x0800, BtnA}, {0x1000, BtnMinus}, {0x8000, BtnHome},
    };
    return apply(m, raw);
}

uint32_t mapKpadNunchuk(uint32_t coreRaw, uint32_t nunchukRaw) {
    uint32_t out = mapKpadCore(coreRaw);
    if (nunchukRaw & 0x4000) out |= BtnC;
    if (nunchukRaw & 0x2000) out |= BtnZ;
    return out;
}

uint32_t mapKpadClassic(uint32_t raw) {
    static const Map m[] = {
        {0x00000001, BtnUp}, {0x00000002, BtnLeft}, {0x00000004, BtnZR}, {0x00000008, BtnX},
        {0x00000010, BtnA}, {0x00000020, BtnY}, {0x00000040, BtnB}, {0x00000080, BtnZL},
        {0x00000200, BtnR}, {0x00000400, BtnPlus}, {0x00000800, BtnHome}, {0x00001000, BtnMinus},
        {0x00002000, BtnL}, {0x00004000, BtnDown}, {0x00008000, BtnRight},
    };
    return apply(m, raw);
}

uint32_t mapKpadPro(uint32_t raw) {
    static const Map m[] = {
        {0x00000001, BtnUp}, {0x00000002, BtnLeft}, {0x00000004, BtnZR}, {0x00000008, BtnX},
        {0x00000010, BtnA}, {0x00000020, BtnY}, {0x00000040, BtnB}, {0x00000080, BtnZL},
        {0x00000200, BtnR}, {0x00000400, BtnPlus}, {0x00000800, BtnHome}, {0x00001000, BtnMinus},
        {0x00002000, BtnL}, {0x00004000, BtnDown}, {0x00008000, BtnRight},
        {0x00010000, BtnStickR}, {0x00020000, BtnStickL},
    };
    return apply(m, raw);
}

DeviceKind kindFromExtension(uint8_t ext, bool hasMotionPlus) {
    switch (ext) {
        case 0x00: return hasMotionPlus ? DeviceKind::WiiRemotePlus : DeviceKind::WiiRemote;
        case 0x05: return DeviceKind::WiiRemotePlus;
        case 0x01: case 0x06: return DeviceKind::WiiRemoteNunchuk;
        case 0x02: case 0x07: return DeviceKind::WiiRemoteClassic;
        case 0x1f: return DeviceKind::ProController;
        default: return DeviceKind::Unknown;
    }
}

int motionPlusMode(uint8_t ext, bool wanted) {
    if (!wanted) return 0;
    switch (ext) {
        case 0x00: case 0x05: return 4;
        case 0x01: case 0x06: return 5;
        case 0x02: case 0x07: return 7;
        default: return 0;
    }
}

Vec2 clampStick(float x, float y) {
    auto c = [](float v) { return std::isfinite(v) ? (v < -1.f ? -1.f : (v > 1.f ? 1.f : v)) : 0.f; };
    return {c(x), c(y)};
}

int batteryFromWpad(uint8_t level) { return level <= 4 ? level : -1; }
int batteryFromVpad(uint8_t level) { return level <= 5 ? level : -1; }
bool vpadCharging(uint8_t level) { return level == 6; }

bool probeMeansDisconnected(int32_t wpadError) { return wpadError == -1; }

float finiteOr0(float v) { return std::isfinite(v) ? v : 0.f; }
Vec3 finiteOr0(Vec3 v) { return {finiteOr0(v.x), finiteOr0(v.y), finiteOr0(v.z)}; }
