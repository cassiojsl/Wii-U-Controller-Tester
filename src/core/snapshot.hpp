#pragma once
#include <cstdint>

enum class DeviceKind { GamePad, ProController, WiiRemote, WiiRemotePlus, WiiRemoteNunchuk, WiiRemoteClassic, GameCube, Unknown };

// Unified button bits shared by every controller type.
enum Btn : uint32_t {
    BtnA = 1u << 0, BtnB = 1u << 1, BtnX = 1u << 2, BtnY = 1u << 3,
    BtnL = 1u << 4, BtnR = 1u << 5, BtnZL = 1u << 6, BtnZR = 1u << 7,
    BtnPlus = 1u << 8, BtnMinus = 1u << 9, BtnHome = 1u << 10,
    BtnUp = 1u << 11, BtnDown = 1u << 12, BtnLeft = 1u << 13, BtnRight = 1u << 14,
    BtnOne = 1u << 15, BtnTwo = 1u << 16, BtnC = 1u << 17, BtnZ = 1u << 18,
    BtnStickL = 1u << 19, BtnStickR = 1u << 20, BtnTv = 1u << 21,
};
constexpr int kBtnCount = 22;

struct Vec2 { float x = 0, y = 0; };
struct Vec3 { float x = 0, y = 0, z = 0; };
// Rotation as three columns: where the controller's own x, y and z axes point.
struct Mat3 { Vec3 x{1, 0, 0}, y{0, 1, 0}, z{0, 0, 1}; };
struct TouchPoint { float x = 0, y = 0, pressure = 0; bool valid = false; };

struct Snapshot {
    DeviceKind kind = DeviceKind::Unknown;
    bool connected = false;
    uint32_t buttons = 0;
    uint32_t pressedSince = 0;  // Btn bits pressed since the last poll (catches quick taps)
    Vec2 stickL, stickR;
    float triggerL = 0, triggerR = 0;
    Vec3 gyro, accel;
    bool hasGyro = false, hasAccel = false;
    Vec3 nunchukAccel;        // the Nunchuk's own accelerometer (g)
    bool hasNunchukAccel = false;
    Mat3 orient;              // orientation from the system (GamePad, Wii MotionPlus)
    bool hasOrient = false;
    Vec2 pointer;
    bool hasPointer = false, pointerValid = false;
    TouchPoint touch[2];
    bool hasTouch = false;
    int battery = -1;     // 0..batteryMax, -1 unknown
    int batteryMax = 4;   // steps the controller reports: 4 (Wii Remote, Pro), 5 (GamePad)
    bool charging = false;
    int volume = -1;          // GamePad volume slider, 0..255 (-1 unknown)
    int headphones = -1;      // GamePad headphone jack: 1 plugged, 0 not, -1 unknown
    Vec3 mag;                 // GamePad magnetometer (raw)
    bool hasMag = false;
    uint8_t extensionType = 0;
    uint32_t rawButtons = 0;
    uint32_t sampleSeq = 0;  // incremented by the backend for every new hardware sample
};
