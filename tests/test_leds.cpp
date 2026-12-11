#include "check.hpp"
#include "core/leds.hpp"
#include "core/nav.hpp"

TEST(player_led_lights_the_channel_number) {
    CHECK(playerLed(0) == 1);
    CHECK(playerLed(1) == 2);
    CHECK(playerLed(3) == 8);
}

TEST(led_channel_maps_kpad_devices) {
    CHECK(ledChannel(0) == -1);  // GamePad
    CHECK(ledChannel(1) == 0);
    CHECK(ledChannel(4) == 3);
    CHECK(ledChannel(5) == -1);  // GameCube
}

TEST(leds_show_the_test_pattern_only_while_testing) {
    CHECK(ledsToShow(2, 0x0F, true) == 0x0F);
    CHECK(ledsToShow(2, 0x00, true) == 0x00);   // all off is a valid test pattern
    CHECK(ledsToShow(2, 0x0F, false) == playerLed(2));
}

TEST(only_wii_remotes_and_pro_have_leds) {
    CHECK(hasLeds(DeviceKind::WiiRemote));
    CHECK(hasLeds(DeviceKind::WiiRemoteNunchuk));
    CHECK(hasLeds(DeviceKind::ProController));
    CHECK(!hasLeds(DeviceKind::GamePad));
    CHECK(!hasLeds(DeviceKind::GameCube));
}

TEST(only_wii_remotes_have_a_speaker) {
    CHECK(hasRemoteSpeaker(DeviceKind::WiiRemote));
    CHECK(hasRemoteSpeaker(DeviceKind::WiiRemoteClassic));
    CHECK(!hasRemoteSpeaker(DeviceKind::ProController));
    CHECK(!hasRemoteSpeaker(DeviceKind::GamePad));
}

TEST(sound_tab_is_offered_for_wii_remotes) {
    CHECK(tabAvailable(TabSound, DeviceKind::WiiRemote));
    CHECK(tabAvailable(TabSound, DeviceKind::GamePad));
    CHECK(!tabAvailable(TabSound, DeviceKind::ProController));
    CHECK(!tabAvailable(TabSound, DeviceKind::GameCube));
}
