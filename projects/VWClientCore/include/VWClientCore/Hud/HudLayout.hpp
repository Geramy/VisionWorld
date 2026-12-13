#pragma once

#include <VWClientCore/Hud/HudFrame.hpp>
#include <VWClientCore/Hud/HudSpots.hpp>
#include <VWClientCore/Options/BoardFit.hpp>

#include <array>

namespace vw::client {

/// Where the points of the view are on one kind of device.
struct HudLayout {
    std::array<HudSpot, HudPoints::kCount> spots = HudSpots::kAll;
    /// How much nearer to the middle than HudFrame::side things end, in radians.
    std::array<float, HudPoints::kCount> insets{};
    /// Things lie on the screen of a phone. In a headset they face the eyes.
    bool is_flat = false;
    /// Between two things at one point, in radians at the middle of the view.
    float gap = HudSpots::kGap;
    /// See BoardFit.
    float option_radians_per_point = BoardFit::kUsualRadiansPerPoint;

    [[nodiscard]] constexpr const HudSpot& at(HudPoint point) const {
        return spots[static_cast<std::size_t>(point)];
    }
    [[nodiscard]] constexpr float inset(HudPoint point) const {
        return insets[static_cast<std::size_t>(point)];
    }
};

}  // namespace vw::client
