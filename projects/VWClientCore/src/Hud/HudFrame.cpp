#include <VWClientCore/Hud/HudFrame.hpp>

#include <algorithm>

namespace vw::client {
namespace {

constexpr auto kDegree = HudSpots::kDegree;
constexpr float kMetres = HudSpots::at(HudPoint::Left).metres;
/// Lenses show less in the corners than these windows say, and headsets sit a little askew.
constexpr float kMargin = 3 * kDegree;
constexpr float kStep = 0.25F * kDegree;

bool all_see(std::span<const EyeWindow> eyes, float side, float pitch, float margin = kMargin) {
    return std::ranges::all_of(eyes, [&](const EyeWindow& eye) {
        return eye.sees(side, pitch, kMetres, margin) && eye.sees(-side, pitch, kMetres, margin);
    });
}

}  // namespace

HudFrame HudFrame::within(std::span<const EyeWindow> eyes, float side) {
    HudFrame frame;
    frame.side = std::clamp(side, kNearestSide, kFarthestSide);
    while (frame.side > kStep && !all_see(eyes, frame.side, 0.0F)) {
        frame.side -= kStep;
    }
    while (frame.top > kStep && !all_see(eyes, frame.side, frame.top)) {
        frame.top -= kStep;
    }
    while (frame.bottom < -kStep && !all_see(eyes, frame.side, frame.bottom)) {
        frame.bottom += kStep;
    }
    return frame;
}

float HudFrame::lowest(std::span<const EyeWindow> eyes) {
    /// A full row ends there.
    constexpr float kHalfRow = 26 * kDegree;
    constexpr float kRowMargin = 2 * kDegree;
    auto pitch = -60 * kDegree;
    while (pitch < -kStep && !all_see(eyes, kHalfRow, pitch, kRowMargin)) {
        pitch += kStep;
    }
    return pitch;
}

}  // namespace vw::client
