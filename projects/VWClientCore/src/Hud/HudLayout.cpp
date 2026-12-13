#include <VWClientCore/Hud/HudLayout.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {

namespace {

constexpr auto kDegree = HudSpots::kDegree;
/// From the middle of a button to the lower edge of its name.
constexpr float kBelowMiddle = 3 * kDegree;

}  // namespace

HudLayout HudLayout::with_menu_bar(float lowest) {
    // At the bottom of the view, as low as eyes get without the head, which takes the bar along.
    // A headset shows 50 degrees below the middle.
    constexpr float kUsualPitch = -30 * kDegree;
    constexpr float kLeftEnd = 26 * kDegree;
    /// So that all buttons fit between both ends.
    constexpr float kBetween = 0.6F * kDegree;
    constexpr float kMessage = 2.2F * kDegree;

    HudLayout layout;
    const auto pitch = std::max(kUsualPitch, lowest + kMessage + HudSpots::kGap + kBelowMiddle);
    // So much makes it a straight line for the eyes: tan(pitch) * cos(yaw), near the middle.
    const auto rise = std::sin(-pitch) * std::cos(pitch) / 2;
    layout.row = HudRow{.pitch = pitch, .rise = rise, .gap = kBetween, .left_end = kLeftEnd};
    auto& messages = layout.spots[static_cast<std::size_t>(HudPoint::BottomCenter)];
    messages.begin = pitch - kBelowMiddle - HudSpots::kGap;
    messages.end = -46 * kDegree;
    messages.metres = layout.row->metres;
    messages.follows = true;
    return layout;
}

std::optional<float> HudLayout::bottom_of_row() const {
    return row ? std::optional{row->pitch - kBelowMiddle} : std::nullopt;
}

}  // namespace vw::client
