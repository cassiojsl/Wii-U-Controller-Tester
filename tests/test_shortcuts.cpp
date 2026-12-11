#include "check.hpp"
#include "core/nav.hpp"
#include "core/shortcuts.hpp"

static const uint32_t kCombo = BtnB;  // B and the D-pad are on every controller

TEST(combo_and_dpad_changes_tab_once_per_press) {
    Shortcuts sc;
    CHECK(sc.update(kCombo, 0.0).tabStep == 0);
    CHECK(sc.comboHeld());
    CHECK(sc.update(kCombo | BtnRight, 0.1).tabStep == 1);
    CHECK(sc.update(kCombo | BtnRight, 0.2).tabStep == 0);  // still held: no repeat
    CHECK(sc.update(kCombo, 0.3).tabStep == 0);
    CHECK(sc.update(kCombo | BtnLeft, 0.4).tabStep == -1);
}

TEST(dpad_alone_does_nothing) {
    Shortcuts sc;
    CHECK(sc.update(BtnRight, 0.0).tabStep == 0);
    CHECK(sc.update(BtnMinus | BtnRight, 0.1).tabStep == 0);  // − is not the modifier
    CHECK(!sc.comboHeld());
}

TEST(holding_home_shows_nothing_for_the_first_second) {
    Shortcuts sc;
    sc.update(BtnHome, 0.0);
    sc.update(BtnHome, 0.9);
    CHECK(sc.exitProgress(0.9) == 0.f);  // a press to test HOME shows no pop-up
    CHECK(!sc.exitShown(0.9));
    CHECK(sc.exitShown(1.0));
}

TEST(holding_home_exits_two_seconds_after_the_popup) {
    Shortcuts sc;
    CHECK(!sc.update(BtnHome, 0.0).exit);
    CHECK(sc.exitProgress(2.0) > 0.45f && sc.exitProgress(2.0) < 0.55f);
    CHECK(!sc.update(BtnHome, 2.9).exit);
    CHECK(sc.update(BtnHome, 3.0).exit);
}

TEST(short_home_press_is_just_a_button_test) {
    Shortcuts sc;
    sc.update(BtnHome, 0.0);
    sc.update(0, 0.3);  // released
    CHECK(sc.exitProgress(0.3) == 0.f);
    CHECK(!sc.update(BtnHome, 5.0).exit);  // a new hold starts from zero
    CHECK(sc.update(BtnHome, 8.0).exit);
}

TEST(right_pressed_before_minus_does_not_count) {
    Shortcuts sc;
    sc.update(BtnRight, 0.0);
    CHECK(sc.update(BtnRight | BtnB, 0.1).tabStep == 0);  // Right must be pressed while B is held
}

TEST(gamecube_uses_start_for_home) {
    // No HOME on a GameCube controller: holding START exits, on every tab.
    CHECK(shortcutButtons(DeviceKind::GameCube, BtnB | BtnRight, false) == (BtnB | BtnRight));
    CHECK(shortcutButtons(DeviceKind::GameCube, BtnPlus, false) == BtnHome);
}

TEST(home_hold_exits_only_on_the_buttons_tab) {
    // Buttons tab: HOME is under test, so holding it is the way out.
    CHECK(!systemHomeMenu(TabButtons));
    CHECK(shortcutButtons(DeviceKind::ProController, BtnHome | BtnB, false) == (BtnHome | BtnB));
    // Other tabs: HOME opens the Wii U HOME menu, so it never counts toward the exit.
    CHECK(systemHomeMenu(TabSticks));
    CHECK(systemHomeMenu(TabCamera));
    CHECK(shortcutButtons(DeviceKind::GamePad, BtnHome | BtnB, true) == BtnB);
}

TEST(gamecube_start_hold_exits_on_every_tab) {
    // START is not a HOME button: the HOME menu never takes it.
    CHECK(shortcutButtons(DeviceKind::GameCube, BtnPlus, true) == BtnHome);
}
