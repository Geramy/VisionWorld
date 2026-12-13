#include <VWClientCore/Names/TagLook.hpp>

#include <algorithm>

namespace vw::client {
namespace {

constexpr float kHeightMetres = 0.11F;
/// Names grow with distance to stay readable: this is about one degree of view.
constexpr float kLeastHeightPerMetre = 0.0175F;
/// Close by they take no more of the view than at four metres.
constexpr float kMostHeightPerMetre = kHeightMetres / 4.0F;
constexpr float kGapInHeights = 0.4F;

/// Someone who stands where the viewer is has no name in the viewer's face.
constexpr float kGoneCloserThanMetres = 0.4F;
constexpr float kClearFromMetres = 0.9F;
constexpr float kFadeFromMetres = 15.0F;

float share(float from, float to, float value) {
    return std::clamp((value - from) / (to - from), 0.0F, 1.0F);
}

}  // namespace

TagLook TagLook::at(float metres, float scale) {
    const auto height = std::clamp(kHeightMetres * scale, kLeastHeightPerMetre * metres,
                                   kMostHeightPerMetre * metres);
    return {.height_metres = height,
            .gap_metres = kGapInHeights * height,
            .opacity = share(kGoneCloserThanMetres, kClearFromMetres, metres) *
                       share(kMaxMetres, kFadeFromMetres, metres)};
}

}  // namespace vw::client
