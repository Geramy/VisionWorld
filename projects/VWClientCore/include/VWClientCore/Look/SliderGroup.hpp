#pragma once

#include <VWShared/Avatar/Skeleton.hpp>

#include <span>
#include <vector>

namespace vw::client {

/// Sliders that players look for together.
struct SliderGroup {
    const char* title;
    /// Or of the rest of the body.
    bool is_of_face;
    std::vector<avatar::LookSlider> sliders;

    /// All groups, from the whole body to the ears, with those of `available` in them. None
    /// of them is empty.
    static std::vector<SliderGroup> of(std::span<const avatar::LookSlider> available);
};

}  // namespace vw::client
