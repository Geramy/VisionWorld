#pragma once

#include <VWClientCore/View/HeadFollower.hpp>

#include <numbers>

namespace vw::client {

/// How large the small map is and where it hangs. Everything to adjust is here.
struct MapLook {
    static constexpr float kDegree = std::numbers::pi_v<float> / 180.0F;

    /// To the upper right, but within an easy turn of the eyes. It stays where it is
    /// from looking straight at it up to 30 degrees away from it.
    static constexpr HeadFollower::Settings kPlace{.yaw = -17.0F * kDegree,
                                                   .pitch = 10.0F * kDegree,
                                                   .metres = 1.75F,
                                                   .still_yaw = -11.0F * kDegree,
                                                   .still_pitch = 6.0F * kDegree,
                                                   .still_radius = 19.0F * kDegree};
    /// 12 degrees across, as wide as a fist at arm's length and half of another.
    static constexpr float kRadiusMetres = 0.19F;

    /// How much land fits between the middle and the rim.
    static constexpr float kReachMetres = 160.0F;
};

}  // namespace vw::client
