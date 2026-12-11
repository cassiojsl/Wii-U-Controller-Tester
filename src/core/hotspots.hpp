#pragma once
#include <cstdint>
#include "core/snapshot.hpp"

// A button area on a controller picture. Coordinates are 0..1 of the image.
struct Hotspot {
    enum Shape { Circle, RoundRect };
    uint32_t btn;
    Shape shape;
    float cx, cy, w, h;
    const char* label;  // text drawn on the button by the app
};

// Everything the UI needs to draw one controller picture.
struct ArtSpec {
    const char* file;      // path inside romfs
    float aspect;          // width / height
    const Hotspot* spots;
    int spotCount;
    Vec2 stickL, stickR;   // stick centers, {-1,-1} when absent
    float stickRadius;     // stick travel, as a fraction of image width
    bool light;            // white controller (labels drawn dark)
    bool handDrawn;        // detailed picture with its own letters: labels drawn only when lit
};

// The Classic Controller comes in two models that the console reports the same way.
// The player picks which one is in hand; every other controller ignores the model.
enum class ClassicModel { Pro, Original };

// Analog L/R triggers with a click at the end: the original Classic and the GameCube.
// The Classic Pro has digital L and R buttons instead.
bool analogTriggers(DeviceKind kind, ClassicModel model);

const ArtSpec* artFor(DeviceKind kind, ClassicModel model = ClassicModel::Pro);  // nullptr for Unknown

// Short helpers over artFor().
struct HotspotList {
    const Hotspot* first;
    int count;
    const Hotspot* begin() const { return first; }
    const Hotspot* end() const { return first + count; }
    bool empty() const { return count == 0; }
};
HotspotList hotspotsFor(DeviceKind kind, ClassicModel model = ClassicModel::Pro);
// Every button tested for a controller: the buttons drawn in its art.
uint32_t buttonsOf(DeviceKind kind);
const char* artFile(DeviceKind kind, ClassicModel model = ClassicModel::Pro);
float artAspect(DeviceKind kind, ClassicModel model = ClassicModel::Pro);
Vec2 stickCenterL(DeviceKind kind, ClassicModel model = ClassicModel::Pro);
Vec2 stickCenterR(DeviceKind kind, ClassicModel model = ClassicModel::Pro);
float stickRadius(DeviceKind kind, ClassicModel model = ClassicModel::Pro);
