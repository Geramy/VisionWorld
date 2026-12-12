#include <VWClientCore/Hud/HudFrame.hpp>

#include <algorithm>

namespace vw::client {
namespace {

constexpr auto kDegree = HudSpots::kDegree;
constexpr float kMetres = HudSpots::at(HudPoint::Left).metres;
/// Lenses show less in the corners than these windows say, and headsets sit a little askew.
constexpr float kMargin = 3 * kDegree;
constexpr float kStep = 0.25F * kDegree;

bool all_see(std::span<const EyeWindow> eyes, float side, float pitch) {
    return std::ranges::all_of(eyes, [&](const EyeWindow& eye) {
        return eye.sees(side, pitch, kMetres, kMargin) && eye.sees(-side, pitch, kMetres, kMargin);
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

}  // namespace vw::client
