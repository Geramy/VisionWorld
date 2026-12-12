#pragma once

#include <VWShared/Hud/HudPoints.hpp>

#include <array>
#include <numbers>

namespace vw::client {

/// The part of the view that belongs to one point, in radians from the view's middle. Things line up from `begin` towards `end`.
struct HudSpot {
    /// To the left.
    float yaw = 0.0F;
    float half_width = 0.0F;
    /// Upwards.
    float begin = 0.0F;
    float end = 0.0F;
    float metres = 1.75F;
};

/// Where the points of the view are. Everything to adjust is here.
///
/// No two of them overlap, and the middle stays free. The first things at each are near
/// enough to see without effort, as the head cannot turn towards them.
struct HudSpots {
    static constexpr float kDegree = std::numbers::pi_v<float> / 180.0F;

    [[nodiscard]] static constexpr const HudSpot& at(HudPoint point) {
        return kAll[static_cast<std::size_t>(point)];
    }

    /// The corners have room for the map and the menu's button, the upper ones also for
    /// a clock.
    static constexpr std::array<HudSpot, HudPoints::kCount> kAll{{
        {17 * kDegree, 7 * kDegree, 1 * kDegree, 24 * kDegree},
        {0, 9 * kDegree, 11 * kDegree, 24 * kDegree},
        {-17 * kDegree, 7 * kDegree, 1 * kDegree, 24 * kDegree},
        {19 * kDegree, 7 * kDegree, 0.9F * kDegree, -8 * kDegree},
        {-19 * kDegree, 7 * kDegree, 0.9F * kDegree, -8 * kDegree},
        {18 * kDegree, 7 * kDegree, -8.1F * kDegree, -27 * kDegree},
        {0, 10 * kDegree, -9 * kDegree, -24 * kDegree, 1.5F},
        {-18 * kDegree, 7 * kDegree, -8.1F * kDegree, -27 * kDegree},
    }};
    /// Between two things at one point.
    static constexpr float kGap = 1 * kDegree;
};

}  // namespace vw::client
