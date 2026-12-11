#include "check.hpp"
#include "core/names.hpp"

TEST(every_button_has_a_name) {
    for (int b = 0; b < kBtnCount; ++b) CHECK(btnName(1u << b)[0] != '\0');
    CHECK_STR(btnName(BtnA), "A");
    CHECK_STR(btnName(BtnStickL), "L3");
    CHECK_STR(btnName(BtnUp), "Up");
    CHECK_STR(btnName(0), "?");
}
TEST(every_kind_has_a_name) {
    CHECK_STR(kindName(DeviceKind::GamePad), "GamePad");
    CHECK_STR(kindName(DeviceKind::ProController), "Pro Controller");
    CHECK_STR(kindName(DeviceKind::WiiRemote), "Wii Remote");
    CHECK_STR(kindName(DeviceKind::WiiRemotePlus), "Wii Remote Plus");
    CHECK_STR(kindName(DeviceKind::WiiRemoteNunchuk), "Wii Remote + Nunchuk");
    CHECK_STR(kindName(DeviceKind::WiiRemoteClassic), "Classic Controller");
    CHECK_STR(kindName(DeviceKind::Unknown), "Unknown");
}

TEST(gamecube_names) {
    CHECK_STR(kindName(DeviceKind::GameCube), "GameCube Controller");
    CHECK_STR(btnNameFor(DeviceKind::GameCube, BtnPlus), "START");  // Start sits on the + bit
    CHECK_STR(btnNameFor(DeviceKind::GamePad, BtnPlus), "+");
}

