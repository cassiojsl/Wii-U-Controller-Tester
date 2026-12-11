#include "check.hpp"
#include "core/gamepad_info.hpp"

TEST(gamepad_firmware_version_is_shown_as_hex) {
    CHECK_STR(firmwareText(0x190C0117), "190C0117");
}

TEST(gamepad_chip_names_follow_the_cdc_codes) {
    CHECK_STR(chipName(0x41), "MS01");
    CHECK_STR(chipName(0x40), "ES3");
    CHECK_STR(chipName(0x99), "0x99");  // unknown code shown raw
}

TEST(gamepad_board_names_mark_retail_units) {
    CHECK_STR(boardName(11), "MASS");
    CHECK_STR(boardName(13), "DRC-I");
    CHECK_STR(boardName(99), "99");
}

TEST(gamepad_mac_address_is_colon_separated) {
    const uint8_t mac[6] = {0x00, 0x1F, 0x32, 0xAB, 0x0C, 0xFF};
    CHECK_STR(macText(mac), "00:1F:32:AB:0C:FF");
}
