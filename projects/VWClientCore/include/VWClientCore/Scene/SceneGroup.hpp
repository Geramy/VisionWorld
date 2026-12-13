#pragma once

#include <cstddef>
#include <cstdint>

namespace vw::client {

/// Things that one call draws: the same model in the same level.
struct SceneGroup {
    [[nodiscard]] bool operator==(const SceneGroup&) const = default;

    std::uint32_t model = 0;
    /// 0 is the finest.
    std::uint32_t level = 0;
    /// Where they are in the array of instances.
    std::size_t first = 0;
    std::size_t count = 0;
};

}  // namespace vw::client
