#include <VWClient/Hud/HudFit.hpp>

#include <VWClient/Hud/EyeWindows.hpp>

namespace vw::client {

void HudFit::apply(PlayerHud& hud, cp_drawable_t drawable) {
    const auto eyes = eye_windows(drawable);
    hud.fit(eyes);
    log_.write_once(drawable, eyes, hud.frame(), hud.layout());
}

}  // namespace vw::client
