#pragma once

#include <VWShared/Avatar/Vector3.hpp>

#include <array>
#include <cstddef>
#include <cstdint>

namespace vw::client {

/// What the list of drawn things has to know of a model.
struct SceneModel {
    static constexpr std::size_t kMostLevels = 4;

    /// Models with the same number need the same pipeline and pictures, so they are drawn one
    /// after the other.
    std::uint32_t state = 0;
    /// The box that holds it at size 1.
    avatar::Vector3 low{-0.5F, -0.5F, -0.5F};
    avatar::Vector3 high{0.5F, 0.5F, 0.5F};
    std::size_t levels = 1;
    /// Square metres of the usual triangle of each level at size 1, the finest level first.
    std::array<float, kMostLevels> triangle_areas{};
};

}  // namespace vw::client
