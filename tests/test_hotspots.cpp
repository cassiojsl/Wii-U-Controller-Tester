#include "check.hpp"
#include "core/hotspots.hpp"

static const DeviceKind kKinds[] = {
    DeviceKind::GamePad, DeviceKind::ProController, DeviceKind::WiiRemote,
    DeviceKind::WiiRemotePlus, DeviceKind::WiiRemoteNunchuk, DeviceKind::WiiRemoteClassic,
};

static bool has(DeviceKind k, uint32_t btn) {
    for (auto& h : hotspotsFor(k)) if (h.btn == btn) return true;
    return false;
}

TEST(every_kind_has_art_and_hotspots) {
    for (auto k : kKinds) {
        CHECK(artFile(k) != nullptr);
        CHECK(!hotspotsFor(k).empty());
        CHECK(artAspect(k) > 0.1f);
    }
    CHECK(artFile(DeviceKind::Unknown) == nullptr);
    CHECK(hotspotsFor(DeviceKind::Unknown).empty());
}

TEST(hotspots_inside_unit_square) {
    for (auto k : kKinds)
        for (auto& h : hotspotsFor(k)) {
            CHECK(h.cx - h.w / 2 >= 0 && h.cx + h.w / 2 <= 1);
            CHECK(h.cy - h.h / 2 >= 0 && h.cy + h.h / 2 <= 1);
        }
}

TEST(no_duplicate_button_per_kind) {
    for (auto k : kKinds) {
        uint32_t seen = 0;
        for (auto& h : hotspotsFor(k)) { CHECK((seen & h.btn) == 0); seen |= h.btn; }
    }
}

TEST(required_buttons_present) {
    const uint32_t face = BtnA | BtnB | BtnX | BtnY | BtnPlus | BtnMinus | BtnHome | BtnUp | BtnDown | BtnLeft | BtnRight;
    const uint32_t shoulders = BtnL | BtnR | BtnZL | BtnZR;
    const uint32_t remote = BtnA | BtnB | BtnOne | BtnTwo | BtnPlus | BtnMinus | BtnHome | BtnUp | BtnDown | BtnLeft | BtnRight;
    struct { DeviceKind k; uint32_t want; } t[] = {
        {DeviceKind::GamePad, face | shoulders | BtnStickL | BtnStickR | BtnTv},
        {DeviceKind::ProController, face | shoulders | BtnStickL | BtnStickR},
        {DeviceKind::WiiRemote, remote},
        {DeviceKind::WiiRemotePlus, remote},
        {DeviceKind::WiiRemoteNunchuk, remote | BtnC | BtnZ},
        {DeviceKind::WiiRemoteClassic, face | shoulders},
    };
    for (auto& c : t)
        for (int b = 0; b < kBtnCount; ++b)
            if (c.want & (1u << b)) CHECK(has(c.k, 1u << b));
}

TEST(stick_centers_match_hardware) {
    CHECK(stickCenterL(DeviceKind::GamePad).x > 0 && stickCenterR(DeviceKind::GamePad).x > 0);
    CHECK(stickCenterL(DeviceKind::ProController).x > 0 && stickCenterR(DeviceKind::ProController).x > 0);
    CHECK(stickCenterL(DeviceKind::WiiRemoteClassic).x > 0 && stickCenterR(DeviceKind::WiiRemoteClassic).x > 0);
    CHECK(stickCenterL(DeviceKind::WiiRemoteNunchuk).x > 0 && stickCenterR(DeviceKind::WiiRemoteNunchuk).x < 0);
    CHECK(stickCenterL(DeviceKind::WiiRemote).x < 0 && stickCenterR(DeviceKind::WiiRemote).x < 0);
    CHECK(stickRadius(DeviceKind::GamePad) > 0.01f);
}

static const Hotspot* spot(DeviceKind k, uint32_t btn) {
    for (auto& h : hotspotsFor(k)) if (h.btn == btn) return &h;
    return nullptr;
}

TEST(user_drawings_are_hand_drawn) {
    for (DeviceKind k : {DeviceKind::GamePad, DeviceKind::ProController, DeviceKind::WiiRemote,
                         DeviceKind::WiiRemoteNunchuk, DeviceKind::WiiRemoteClassic, DeviceKind::GameCube})
        CHECK(artFor(k)->handDrawn);
}

TEST(shoulders_sit_in_top_view_above_sticks) {
    for (DeviceKind k : {DeviceKind::GamePad, DeviceKind::ProController, DeviceKind::WiiRemoteClassic}) {
    CHECK(spot(k, BtnZL)->cy < spot(k, BtnL)->cy);
    CHECK(spot(k, BtnZR)->cy < spot(k, BtnR)->cy);
    CHECK(spot(k, BtnL)->cy < stickCenterL(k).y - 0.1f);
    CHECK(spot(k, BtnR)->cy < stickCenterR(k).y - 0.1f);
    CHECK(spot(k, BtnZL)->cx < 0.5f && spot(k, BtnZR)->cx > 0.5f);  // ZL on the left, as on the hardware
    }
}

TEST(gamecube_has_art_with_both_sticks_and_analog_trigger_spots) {
    const ArtSpec* a = artFor(DeviceKind::GameCube);
    CHECK(a != nullptr);
    CHECK(a->stickL.x > 0 && a->stickR.x > 0);
    bool l = false, r = false, z = false;
    for (int i = 0; i < a->spotCount; ++i) {
        l |= a->spots[i].btn == BtnL;
        r |= a->spots[i].btn == BtnR;
        z |= a->spots[i].btn == BtnZ;
    }
    CHECK(l && r && z);
}

TEST(gamepad_buttons_are_the_ones_drawn_in_the_art) {
    uint32_t drawn = 0;
    for (const Hotspot& h : hotspotsFor(DeviceKind::GamePad)) drawn |= h.btn;
    CHECK(buttonsOf(DeviceKind::GamePad) == drawn);
    CHECK(buttonsOf(DeviceKind::GamePad) & BtnA);
}

TEST(gamecube_triggers_and_z_sit_in_top_view) {
    const DeviceKind k = DeviceKind::GameCube;
    CHECK(spot(k, BtnL)->cy < stickCenterL(k).y - 0.1f);
    CHECK(spot(k, BtnR)->cy < stickCenterL(k).y - 0.1f);
    CHECK(spot(k, BtnZ)->cy < stickCenterL(k).y - 0.1f);
    CHECK(spot(k, BtnL)->cx < 0.5f && spot(k, BtnR)->cx > 0.5f);
}

TEST(classic_original_has_its_own_picture_with_the_same_buttons) {
    const DeviceKind k = DeviceKind::WiiRemoteClassic;
    CHECK_STR(artFile(k), "img/classic.png");  // the Pro is the default
    CHECK_STR(artFile(k, ClassicModel::Original), "img/classic_original.png");
    uint32_t pro = 0, original = 0;
    for (auto& h : hotspotsFor(k)) pro |= h.btn;
    for (auto& h : hotspotsFor(k, ClassicModel::Original)) original |= h.btn;
    CHECK(pro == original);
    CHECK(stickCenterL(k, ClassicModel::Original).x > 0 && stickCenterR(k, ClassicModel::Original).x > 0);
    CHECK(artAspect(k, ClassicModel::Original) > 0.1f);
}

TEST(classic_original_triggers_sit_above_its_sticks) {
    const DeviceKind k = DeviceKind::WiiRemoteClassic;
    for (uint32_t b : {BtnZL, BtnZR, BtnL, BtnR}) {
        bool found = false;
        for (auto& h : hotspotsFor(k, ClassicModel::Original))
            if (h.btn == b) { found = true; CHECK(h.cy < stickCenterL(k, ClassicModel::Original).y - 0.1f); }
        CHECK(found);
    }
    CHECK(artFor(k, ClassicModel::Original)->handDrawn);
}

TEST(the_model_only_matters_for_the_classic_controller) {
    CHECK(artFor(DeviceKind::GameCube, ClassicModel::Original) == artFor(DeviceKind::GameCube));
    CHECK(artFor(DeviceKind::GamePad, ClassicModel::Original) == artFor(DeviceKind::GamePad));
}

TEST(only_the_original_classic_and_the_gamecube_have_analog_triggers) {
    CHECK(analogTriggers(DeviceKind::WiiRemoteClassic, ClassicModel::Original));
    CHECK(!analogTriggers(DeviceKind::WiiRemoteClassic, ClassicModel::Pro));  // L and R are digital
    CHECK(analogTriggers(DeviceKind::GameCube, ClassicModel::Pro));           // the model only matters for the Classic
    CHECK(!analogTriggers(DeviceKind::GamePad, ClassicModel::Original));
    CHECK(!analogTriggers(DeviceKind::ProController, ClassicModel::Original));
}
