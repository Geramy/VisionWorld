#pragma once

#include <VWShared/Land/Tile.hpp>

#include <compare>
#include <cstddef>
#include <cstdint>

namespace vw::land {

/// A square of 32 m in a city. Each has its own limit for things.
struct ThingCell {
    static constexpr std::int32_t kTiles = 2;
    static constexpr std::int32_t kPerSide = Tile::kPerSide / kTiles;

    [[nodiscard]] static ThingCell containing(const Tile& tile) {
        return {.x = tile.x / kTiles, .z = tile.z / kTiles};
    }

    [[nodiscard]] std::size_t index() const {
        return static_cast<std::size_t>(z) * kPerSide + static_cast<std::size_t>(x);
    }

    [[nodiscard]] auto operator<=>(const ThingCell&) const = default;

    std::int32_t x = 0;
    std::int32_t z = 0;
};

}  // namespace vw::land
