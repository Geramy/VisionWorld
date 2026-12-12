#pragma once

#include <VWClientCore/Hud/EyeWindow.hpp>

#import <CompositorServices/CompositorServices.h>

#include <vector>

namespace vw::client {

/// What each eye sees in this frame, as the headset tells it.
[[nodiscard]] std::vector<EyeWindow> eye_windows(cp_drawable_t drawable);

}  // namespace vw::client
