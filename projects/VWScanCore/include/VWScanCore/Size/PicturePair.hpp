#pragma once

#include <VWShared/Avatar/Vector3.hpp>

namespace vw::scan {

/// Where the two lenses of one stereo picture were, in the units and axes of the rebuilt model.
struct PicturePair {
    avatar::Vector3 left{};
    avatar::Vector3 right{};
    /// The direction to the top of the picture, of any length.
    avatar::Vector3 picture_up{};
    /// What the camera says, in metres.
    float lens_distance = 0.0F;
};

}  // namespace vw::scan
