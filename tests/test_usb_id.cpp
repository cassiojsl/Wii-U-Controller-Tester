#include "check.hpp"
#include "core/usb_id.hpp"

TEST(usb_ids_match_in_either_byte_order) {
    CHECK(usbIdMatches(0x054C, 0x0268, 0x054C, 0x0268));  // as written in the USB descriptor
    CHECK(usbIdMatches(0x4C05, 0x6802, 0x054C, 0x0268));  // the console hands them over swapped
}

TEST(usb_ids_do_not_match_other_devices_or_mixed_orders) {
    CHECK(!usbIdMatches(0x057E, 0x0337, 0x054C, 0x0268));
    CHECK(!usbIdMatches(0x054C, 0x6802, 0x054C, 0x0268));  // one swapped, one not: not a device
    CHECK(!usbIdMatches(0x4C05, 0x0268, 0x054C, 0x0268));
}
