#include <VWClientCore/Hud/HudLayout.hpp>

namespace vw::client {

HudLayout HudLayout::with_row(float side) {
    constexpr auto kDegree = HudSpots::kDegree;
    // Leaves the way ahead free. A headset draws 25 pixels for a degree at 20 degrees from the
    // middle, and half of that a few degrees further out.
    constexpr float kUsualPitch = -23 * kDegree;
    constexpr float kHalfHeight = 1.5F * kDegree;

    HudLayout layout;
    const auto pitch = kUsualPitch * side / HudFrame::kUsualSide;
    layout.row = HudRow{.pitch = pitch, .rise = 0.6F, .gap = HudSpots::kGap};
    auto& messages = layout.spots[static_cast<std::size_t>(HudPoint::BottomCenter)];
    messages.begin = pitch - kHalfHeight - HudSpots::kGap;
    messages.end = -40 * kDegree;
    messages.metres = layout.row->metres;
    messages.follows = true;
    return layout;
}

}  // namespace vw::client
