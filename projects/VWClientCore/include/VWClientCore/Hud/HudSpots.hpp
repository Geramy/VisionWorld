#pragma once

#include <VWShared/Hud/HudPoints.hpp>

#include <array>
#include <numbers>

namespace vw::client {

/// The part of the view that belongs to one point. Things line up from `begin` towards `end`,
/// in radians upwards of the view's middle.
struct HudSpot {
    enum class Side { Left, Middle, Right };

    /// Things at a side end at HudFrame::side, whatever their size.
    Side side = Side::Middle;
    float half_width = 0.0F;
    float begin = 0.0F;
    float end = 0.0F;
    float metres = 1.75F;
    /// See HudPlace.
    bool follows = false;
};

/// Where the points of the view are. Everything to adjust is here and in HudFrame.
///
/// No two of them overlap, and the middle stays free.
struct HudSpots {
    static constexpr float kDegree = std::numbers::pi_v<float> / 180.0F;

    [[nodiscard]] static constexpr const HudSpot& at(HudPoint point) {
        return kAll[static_cast<std::size_t>(point)];
    }

    /// The sides have room for six round buttons, and the corners for the map and a clock.
    static constexpr std::array<HudSpot, HudPoints::kCount> kAll{{
        {HudSpot::Side::Left, 6 * kDegree, 5.5F * kDegree, 24 * kDegree},
        {HudSpot::Side::Middle, 9 * kDegree, 11 * kDegree, 24 * kDegree},
        {HudSpot::Side::Right, 6 * kDegree, 5.5F * kDegree, 24 * kDegree},
        {HudSpot::Side::Left, 6 * kDegree, 5 * kDegree, -18.1F * kDegree},
        {HudSpot::Side::Right, 6 * kDegree, 5 * kDegree, -18.1F * kDegree},
        {HudSpot::Side::Left, 6 * kDegree, -18.35F * kDegree, -34.5F * kDegree},
        {HudSpot::Side::Middle, 10 * kDegree, -9 * kDegree, -24 * kDegree, 1.5F},
        {HudSpot::Side::Right, 6 * kDegree, -18.35F * kDegree, -34.5F * kDegree},
    }};
    /// Between two things at one point.
    static constexpr float kGap = 1 * kDegree;
};

}  // namespace vw::client
