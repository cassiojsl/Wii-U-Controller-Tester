#pragma once
#include <cstdint>

// UI languages. English is the default; the rest follow the Wii U system language.
enum class Lang { En, Pt, Es, Fr, De, It, Nl, Ru };
constexpr int kLangCount = 8;

// Every UI text. The order must match the table in i18n.cpp.
enum Str {
    S_TabButtons, S_TabSticks, S_TabMotion, S_TabPointer, S_TabBattery, S_TabSound, S_TabCamera, S_TabData,
    S_NoController, S_NoControllerHint, S_ImageMissing,
    S_Tested, S_Reset, S_GreenHint,
    S_Up, S_Down, S_Left, S_Right, S_Unknown,
    S_NoSticks, S_StickLeft, S_StickRight, S_Stick, S_MaxRadius, S_Drift, S_RangeX, S_RangeY, S_RestHint, S_Roundness, S_GateHint,
    S_Gyro, S_Accel, S_NunchukAccel, S_TiltOnlyShort, S_NeedsMotionPlus, S_NoGyro, S_NoAccel,
    S_TouchScreen, S_IRPointer, S_NoPointer, S_Position, S_NoTouch, S_TouchHint1, S_TouchHint2,
    S_IROff, S_Pointer, S_NoSignal, S_SensorBarHint,
    S_BatteryRumble, S_BatFull, S_BatGood, S_BatMedium, S_BatLow, S_BatCritical, S_BatUnknown,
    S_Level, S_LevelNotRead, S_Rumble, S_Stop, S_RumbleShort, S_RumbleLong, S_RumblePulse, S_Rumbling, S_RumbleHint, S_BatteryTip1, S_BatteryTip2,
    S_Controller, S_Channel, S_ReadRate, S_Samples, S_ConnectedFor, S_Extension, S_RawButtons, S_ButtonsUsed,
    S_Yes, S_No, S_StatsHint1, S_StatsHint2,
    S_Disconnected, S_DisconnectedHint, S_Covered,
    S_Music, S_On, S_Off, S_SpeakerTest, S_Side, S_Both, S_Tone, S_Beep, S_Sweep, S_Play,
    S_SoundHint1, S_SoundHint2, S_MusicPaused,
    S_Mic, S_MicHint, S_MicOff, S_RemoteSpeaker, S_RemoteHint1, S_RemoteHint2, S_Leds, S_LedHint, S_CamStarting, S_CamFailed, S_CamHint1, S_CamHint2,
    S_HoldHomeExit, S_ComboHint, S_Recenter, S_RecenterHint, S_TiltOnly, S_NunchukTiltOnly, S_MainStick, S_CStick,
    S_FtChangeTab, S_FtHold, S_FtExit,
    S_FtHomeMenu, S_SensorBar, S_SensorBarIrHint, S_RumbleOff1, S_RumbleOff2,
    S_Firmware, S_FirmwareSlot, S_Hardware, S_UicFirmware, S_MacAddress, S_InfoNotRead, S_BatCharging, S_ChargingNoLevel, S_HomeLed, S_HomeLedHint,
    S_Mag, S_Volume, S_VolRange, S_Headphones, S_Plugged, S_NotPlugged, S_ScreenTest, S_ScreenTestHint, S_ScreenNext, S_ModelPro, S_ModelOriginal, S_Click,
    kStrCount
};

// Wii U "cafe.language" code -> UI language. Languages the font can't draw fall back to English.
Lang langFromWiiU(uint32_t code);

void setLang(Lang lang);
Lang lang();
const char* tr(Str id);  // text in the current language

// Stand-in for a character the pixel font doesn't have (Cyrillic О and П).
// Returns the character itself when there is no stand-in.
uint32_t lookalikeGlyph(uint32_t codepoint);
bool i18nTableOk();      // table has one row per Str, in order (used by tests)
