#include <VWClientCore/Hud/HudLayout.hpp>

#include <algorithm>

namespace vw::client {

HudLayout HudLayout::with_row(float side) {
    constexpr auto kDegree = HudSpots::kDegree;
    // Near the lower edge of what somebody sees who looks straight ahead: a headset shows 50
    // degrees below the middle, and messages need room there too.
    constexpr float kUsualPitch = -35 * kDegree;
    constexpr float kLowestPitch = -39 * kDegree;
    constexpr float kHalfHeight = 1.5F * kDegree;

    HudLayout layout;
    const auto pitch = std::max(kUsualPitch * side / HudFrame::kUsualSide, kLowestPitch);
    layout.row = HudRow{.pitch = pitch, .rise = 0.6F, .gap = HudSpots::kGap};
    auto& messages = layout.spots[static_cast<std::size_t>(HudPoint::BottomCenter)];
    messages.begin = pitch - kHalfHeight - HudSpots::kGap;
    messages.end = -46 * kDegree;
    messages.metres = layout.row->metres;
    messages.follows = true;
    return layout;
}

}  // namespace vw::client
