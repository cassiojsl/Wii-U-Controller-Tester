// Data tab: raw numbers for deeper checks.
#include "core/names.hpp"
#include "ui/format.hpp"
#include "core/i18n.hpp"
#include "ui/tabs.hpp"
#include "ui/theme.hpp"

void drawStatsTab(const TabContext& c) {
    Gfx& g = c.g;
    const Snapshot& s = c.d.snap;
    const DeviceState& d = c.d;
    SDL_FRect in = widgets::card(g, c.area, tr(S_TabData));

    const double hz = d.rate.hz(c.now);
    const int secs = (int)(c.now - d.connectedAt);
    const char* slot = c.device == 0 ? "GamePad" : nullptr;

    const bool pad = s.kind == DeviceKind::GamePad;
    const float step = pad ? 29 : 32;  // the GamePad has extra rows
    float y = in.y;
    auto row = [&](const char* label, const std::string& value, SDL_Color color = theme::text) {
        widgets::valueRow(g, in.x, y, in.w, label, value, color);
        y += step;
    };
    row(tr(S_Controller), kindName(s.kind));
    row(tr(S_Channel), slot ? std::string(slot) : fmt("Wii Remote %d", c.device));
    row(tr(S_ReadRate), fmt("%.0f Hz", hz), hz >= 50 ? theme::good : hz >= 20 ? theme::warn : theme::bad);
    row(tr(S_Samples), fmt("%llu", (unsigned long long)d.rate.total()));
    row(tr(S_ConnectedFor), fmt("%d:%02d", secs / 60, secs % 60));
    if (!pad) row(tr(S_Extension), fmt("0x%02X", s.extensionType));
    row(tr(S_RawButtons), fmt("0x%08X", s.rawButtons));
    row(tr(S_ButtonsUsed), fmt("0x%06X", d.pressedEver));
    row(tr(S_Gyro), s.hasGyro ? tr(S_Yes) : tr(S_No), s.hasGyro ? theme::good : theme::textDim);
    row(tr(S_Accel), s.hasAccel ? tr(S_Yes) : tr(S_No), s.hasAccel ? theme::good : theme::textDim);

    // GamePad firmware and hardware, read from its controller chip.
    if (pad) {
        const GamePadInfo& info = c.padInfo;
        const std::string none = tr(S_InfoNotRead);
        row(tr(S_Firmware), info.ok ? firmwareText(info.firmware) : none, info.ok ? theme::accent : theme::textDim);
        row(tr(S_FirmwareSlot), info.ok ? firmwareText(info.firmwareSlot) : none);
        row(tr(S_Hardware), info.board >= 0 ? boardName(info.board) + " / " + chipName(info.chip) : none);
        row(tr(S_UicFirmware), info.board >= 0 ? firmwareText(info.uic) : none);
        row(tr(S_MacAddress), info.ok ? macText(info.mac) : none);
    }

    g.text(tr(S_StatsHint1), in.x, in.y + in.h - 52, 18, theme::textDim);
    g.text(tr(S_StatsHint2), in.x, in.y + in.h - 28, 18, theme::textDim);
}
