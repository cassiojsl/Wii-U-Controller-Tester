// Camera tab: live picture from the GamePad camera.
#include "core/i18n.hpp"
#include "ui/format.hpp"
#include "ui/tabs.hpp"
#include "ui/theme.hpp"

void drawCameraTab(const TabContext& c) {
    Gfx& g = c.g;
    CameraState& cam = c.camera;
    SDL_FRect in = widgets::card(g, c.area, tr(S_TabCamera));

    // Picture area, 4:3 like the camera, in a sunken frame.
    const float w = in.w, h = w * 3 / 4;
    const SDL_FRect pic = {in.x, in.y, w, h};
    widgets::well(g, {pic.x - 4, pic.y - 4, pic.w + 8, pic.h + 8}, 10);

    if (cam.status == CameraState::Live && cam.w > 0) {
        g.drawPixels(cam.rgba.data(), cam.w, cam.h, cam.fresh, pic);
        cam.fresh = false;
        g.text(fmt("%.0f fps", cam.fps), pic.x + pic.w - 8, pic.y + pic.h + 14, 20, theme::textDim, Align::Right);
    } else {
        const std::string msg = cam.status == CameraState::Failed ? fmt(tr(S_CamFailed), cam.error) : std::string(tr(S_CamStarting));
        g.text(msg, pic.x + pic.w / 2, pic.y + pic.h / 2 - 10, 20,
               cam.status == CameraState::Failed ? theme::bad : theme::textDim, Align::Center);
    }

    g.text(tr(S_CamHint1), in.x, pic.y + pic.h + 50, 18, theme::textDim);
    g.text(tr(S_CamHint2), in.x, pic.y + pic.h + 74, 18, theme::textDim);
}
