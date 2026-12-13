#pragma once

#include <VWShared/Avatar/Vector3.hpp>

#include <algorithm>
#include <cstddef>
#include <string>

namespace vw::client {

/// What is known about a file that the player may import.
struct PreviewFacts {
    /// That of the file, without its ending.
    std::string name{};
    /// The room that it takes, in its own units and axes.
    avatar::Vector3 low{};
    avatar::Vector3 high{};
    /// In the finest level.
    std::size_t triangles = 0;
    std::size_t pictures = 0;
    std::size_t missing_pictures = 0;
    /// Bones or movements, which are left out.
    bool has_skeleton = false;

    [[nodiscard]] float longest_side() const {
        const auto size = high - low;
        return std::max({size.x, size.y, size.z});
    }
};

}  // namespace vw::client
