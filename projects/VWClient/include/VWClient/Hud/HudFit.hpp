#pragma once

#include <VWClient/Debug/ViewLog.hpp>
#include <VWClient/Hud/PlayerHud.hpp>

#import <CompositorServices/CompositorServices.h>

namespace vw::client {

/// Keeps what is fixed in the view inside what the headset shows to both eyes.
class HudFit {
public:
    /// Every frame: the headset may change what the eyes see, and the player their wish.
    void apply(PlayerHud& hud, cp_drawable_t drawable);

private:
    ViewLog log_;
};

}  // namespace vw::client
