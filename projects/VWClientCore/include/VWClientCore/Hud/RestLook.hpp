#pragma once

#include <cmath>

namespace vw::client {

/// How a thing in the row looks between rest and being awake; see HudWake.
struct RestLook {
    /// Of its full size.
    float size = 1.0F;
    float opacity = 1.0F;

    [[nodiscard]] static RestLook of(float awake) {
        constexpr float kRestingSize = 0.95F;
        constexpr float kRestingOpacity = 0.65F;
        return {std::lerp(kRestingSize, 1.0F, awake), std::lerp(kRestingOpacity, 1.0F, awake)};
    }
};

}  // namespace vw::client
