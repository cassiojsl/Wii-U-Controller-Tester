#include "check.hpp"
#include "core/nav.hpp"

static const DeviceKind kAll[] = {
    DeviceKind::GamePad, DeviceKind::ProController, DeviceKind::WiiRemote,
    DeviceKind::WiiRemotePlus, DeviceKind::WiiRemoteNunchuk, DeviceKind::WiiRemoteClassic,
};

TEST(tab_at_hits_each_visible_tab_center) {
    for (DeviceKind k : kAll)
        for (int i = 0; i < kTabCount; ++i) {
            if (!tabAvailable(i, k)) continue;
            SDL_FRectLite r = tabRect(i, k);
            CHECK(tabAt(r.x + r.w / 2, r.y + r.h / 2, k) == i);
        }
}
TEST(tab_at_misses_outside_bar) {
    CHECK(tabAt(5, 5, DeviceKind::GamePad) == -1);
    CHECK(tabAt(640, 600, DeviceKind::GamePad) == -1);
}
TEST(tab_names_exist) {
    for (int i = 0; i < kTabCount; ++i) CHECK(tabName(i) != nullptr);
}
TEST(hit_inside_rect) {
    SDL_FRectLite r{10, 10, 100, 40};
    CHECK(hit(r, 50, 30)); CHECK(!hit(r, 5, 30)); CHECK(!hit(r, 50, 51));
}

TEST(tabs_follow_controller_features) {
    for (int t = 0; t < kTabCount; ++t) CHECK(tabAvailable(t, DeviceKind::GamePad));  // has everything
    // Pro Controller: no motion sensor, no pointer/touch, no speaker.
    CHECK(tabAvailable(TabSticks, DeviceKind::ProController));
    CHECK(!tabAvailable(TabMotion, DeviceKind::ProController));
    CHECK(!tabAvailable(TabPointer, DeviceKind::ProController));
    CHECK(!tabAvailable(TabSound, DeviceKind::ProController));
    // Wii Remote: motion and IR pointer, but no sticks.
    CHECK(!tabAvailable(TabSticks, DeviceKind::WiiRemote));
    CHECK(tabAvailable(TabMotion, DeviceKind::WiiRemotePlus));
    CHECK(tabAvailable(TabPointer, DeviceKind::WiiRemote));
    CHECK(tabAvailable(TabSound, DeviceKind::WiiRemote));  // its own speaker
    // Extensions bring sticks.
    CHECK(tabAvailable(TabSticks, DeviceKind::WiiRemoteNunchuk));
    CHECK(tabAvailable(TabSticks, DeviceKind::WiiRemoteClassic));
    for (DeviceKind k : kAll) {
        CHECK(tabAvailable(TabButtons, k));
        CHECK(tabAvailable(TabBatteryRumble, k));
        CHECK(tabAvailable(TabStats, k));
    }
}

TEST(visible_tabs_fill_the_bar) {
    const SDL_FRectLite first = tabRect(TabButtons, DeviceKind::ProController);
    const SDL_FRectLite last = tabRect(TabStats, DeviceKind::ProController);
    const SDL_FRectLite full = tabRect(TabStats, DeviceKind::GamePad);
    CHECK(first.w > tabRect(TabButtons, DeviceKind::GamePad).w);  // fewer tabs, wider
    CHECK(last.x + last.w == full.x + full.w);                     // same right edge
    CHECK(tabRect(TabMotion, DeviceKind::ProController).w == 0);    // hidden tab has no area
}

TEST(step_tab_skips_hidden_and_wraps) {
    const DeviceKind pro = DeviceKind::ProController;
    CHECK(stepTab(TabSticks, +1, pro) == TabBatteryRumble);
    CHECK(stepTab(TabStats, +1, pro) == TabButtons);
    CHECK(stepTab(TabButtons, -1, pro) == TabStats);
}

TEST(hidden_tab_falls_back_to_buttons) {
    CHECK(tabFor(TabSound, DeviceKind::ProController) == TabButtons);
    CHECK(tabFor(TabMotion, DeviceKind::WiiRemote) == TabMotion);
}

TEST(gamecube_shows_buttons_sticks_rumble_and_data) {
    CHECK(tabAvailable(TabButtons, DeviceKind::GameCube));
    CHECK(tabAvailable(TabSticks, DeviceKind::GameCube));
    CHECK(tabAvailable(TabBatteryRumble, DeviceKind::GameCube));
    CHECK(tabAvailable(TabStats, DeviceKind::GameCube));
    CHECK(!tabAvailable(TabMotion, DeviceKind::GameCube));
    CHECK(!tabAvailable(TabPointer, DeviceKind::GameCube));
    CHECK(!tabAvailable(TabSound, DeviceKind::GameCube));
}

TEST(camera_tab_is_only_for_the_gamepad) {
    CHECK(tabAvailable(TabCamera, DeviceKind::GamePad));
    CHECK(!tabAvailable(TabCamera, DeviceKind::ProController));
    CHECK(!tabAvailable(TabCamera, DeviceKind::WiiRemote));
    CHECK(!tabAvailable(TabCamera, DeviceKind::GameCube));
    CHECK(stepTab(TabSound, +1, DeviceKind::GamePad) == TabCamera);
    CHECK(stepTab(TabSound, +1, DeviceKind::WiiRemote) == TabStats);  // skipped elsewhere
}
