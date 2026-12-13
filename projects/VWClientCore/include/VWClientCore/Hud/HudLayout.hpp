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
    /// How high the buttons of the bar are in the view. This alone moves the bar up or down.
    static constexpr float kBarPitch = -25 * HudSpots::kDegree;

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

    /// For a headset: a bar along the bottom of the view, which begins with the menu's button at
    /// the left, and messages below it. Nothing ends further down than `lowest`; see
    /// HudFrame::lowest.
    [[nodiscard]] static HudLayout with_menu_bar(float lowest = -HudSpots::kDegree * 90);

    /// Whether the pages hide behind the first button; see MenuBar.
    [[nodiscard]] bool has_menu_bar() const { return row && row->left_end; }

    /// Where the lower edge of the row is, if there is one.
    [[nodiscard]] std::optional<float> bottom_of_row() const;

    [[nodiscard]] constexpr const HudSpot& at(HudPoint point) const {
        return spots[static_cast<std::size_t>(point)];
    }
};

}  // namespace vw::client
