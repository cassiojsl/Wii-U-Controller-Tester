#include "core/hotspots.hpp"

#include "core/hotspots_data.inc"

const ArtSpec* artFor(DeviceKind kind, ClassicModel model) {
    switch (kind) {
        case DeviceKind::GamePad: return &kArt_gamepad;
        case DeviceKind::ProController: return &kArt_pro;
        case DeviceKind::WiiRemote:
        case DeviceKind::WiiRemotePlus: return &kArt_wiimote;
        case DeviceKind::WiiRemoteNunchuk: return &kArt_wiimote_nunchuk;
        case DeviceKind::WiiRemoteClassic: return model == ClassicModel::Original ? &kArt_classic_original : &kArt_classic;
        case DeviceKind::GameCube: return &kArt_gamecube;
        default: return nullptr;
    }
}

bool analogTriggers(DeviceKind kind, ClassicModel model) {
    return kind == DeviceKind::GameCube || (kind == DeviceKind::WiiRemoteClassic && model == ClassicModel::Original);
}

HotspotList hotspotsFor(DeviceKind kind, ClassicModel model) {
    const ArtSpec* a = artFor(kind, model);
    return a ? HotspotList{a->spots, a->spotCount} : HotspotList{nullptr, 0};
}
const char* artFile(DeviceKind kind, ClassicModel model) { const ArtSpec* a = artFor(kind, model); return a ? a->file : nullptr; }
float artAspect(DeviceKind kind, ClassicModel model) { const ArtSpec* a = artFor(kind, model); return a ? a->aspect : 0.f; }
Vec2 stickCenterL(DeviceKind kind, ClassicModel model) { const ArtSpec* a = artFor(kind, model); return a ? a->stickL : Vec2{-1, -1}; }
Vec2 stickCenterR(DeviceKind kind, ClassicModel model) { const ArtSpec* a = artFor(kind, model); return a ? a->stickR : Vec2{-1, -1}; }
float stickRadius(DeviceKind kind, ClassicModel model) { const ArtSpec* a = artFor(kind, model); return a ? a->stickRadius : 0.f; }

uint32_t buttonsOf(DeviceKind kind) {
    uint32_t mask = 0;
    for (const Hotspot& h : hotspotsFor(kind)) mask |= h.btn;
    return mask;
}
