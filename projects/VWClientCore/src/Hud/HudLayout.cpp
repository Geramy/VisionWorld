#include <VWClientCore/Hud/HudLayout.hpp>

namespace vw::client {

HudLayout HudLayout::with_row(float side) {
    constexpr auto kDegree = HudSpots::kDegree;
    // At rest, out of the way. Awake it is where a headset still draws 25 pixels for a
    // degree; a few degrees further out it draws half of that.
    constexpr float kUsualPitch = -26 * kDegree;
    constexpr float kLift = 6 * kDegree;
    constexpr float kHalfHeight = 1.5F * kDegree;

    HudLayout layout;
    const auto pitch = kUsualPitch * side / HudFrame::kUsualSide;
    layout.row = HudRow{.pitch = pitch, .rise = 0.6F, .gap = HudSpots::kGap, .lift = kLift};
    auto& messages = layout.spots[static_cast<std::size_t>(HudPoint::BottomCenter)];
    messages.begin = pitch - kHalfHeight - HudSpots::kGap;
    messages.end = -40 * kDegree;
    messages.metres = layout.row->metres;
    messages.follows = true;
    return layout;
}

}  // namespace vw::client
