#pragma once

#include <numbers>

namespace vw::client {

/// How large the small map is and where it is in the view. Everything to adjust is here.
struct MapLook {
    static constexpr float kDegree = std::numbers::pi_v<float> / 180.0F;

    /// To the upper right, but still easy to see without turning the head.
    static constexpr float kYaw = -17.0F * kDegree;
    static constexpr float kPitch = 10.0F * kDegree;
    static constexpr float kMetres = 1.75F;
    /// 12 degrees across, as wide as a fist at arm's length and half of another.
    static constexpr float kRadiusMetres = 0.19F;
    /// Folded, it is a button of 2.6 degrees.
    static constexpr float kButtonMetres = 0.04F;
    static constexpr float kFoldSeconds = 0.2F;

    /// How much land fits between the middle and the rim.
    static constexpr float kReachMetres = 160.0F;
};

}  // namespace vw::client
