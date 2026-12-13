#pragma once

#include <VWClientCore/Hud/HudFrame.hpp>
#include <VWClientCore/Hud/HudRow.hpp>
#include <VWClientCore/Hud/HudSpots.hpp>
#include <VWClientCore/Options/BoardFit.hpp>

#include <array>
#include <optional>

namespace vw::client {

/// Where the points of the view are on one kind of device.
struct HudLayout {
    std::array<HudSpot, HudPoints::kCount> spots = HudSpots::kAll;
    std::optional<HudRow> row{};
    /// False where the row is too short for it.
    bool has_microphone_in_row = true;
    /// Things lie on the screen of a phone. In a headset they face the eyes.
    bool is_flat = false;
    /// Between two things at one point, in radians at the middle of the view.
    float gap = HudSpots::kGap;
    /// See BoardFit.
    float option_radians_per_point = BoardFit::kUsualRadiansPerPoint;

    /// The buttons and the map in a row below the middle of a headset's view, and messages
    /// below that. `side` is HudFrame::side, and the row is the higher the nearer that is.
    [[nodiscard]] static HudLayout with_row(float side);

    [[nodiscard]] constexpr const HudSpot& at(HudPoint point) const {
        return spots[static_cast<std::size_t>(point)];
    }
};

}  // namespace vw::client
