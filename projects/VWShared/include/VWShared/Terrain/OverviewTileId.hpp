#pragma once

#include <VWSchemas/common/Space_generated.h>

#include <compare>
#include <cstdint>

namespace vw {

/// Which square of the world seen from far above. It has as many heights as a chunk
/// of land, but 2 to the power of `level` metres apart.
struct OverviewTileId {
    /// 8 m apart, so a tile is one sector and one city.
    static constexpr std::uint8_t kNear = 3;
    /// 64 m apart, for a look at many cities.
    static constexpr std::uint8_t kFar = 6;

    [[nodiscard]] static OverviewTileId containing(std::uint8_t level,
                                                   const wire::WorldPosition& position);

    [[nodiscard]] std::int64_t step_metres() const { return std::int64_t{1} << level; }
    [[nodiscard]] std::int64_t sectors_per_side() const { return level == kFar ? 8 : 1; }

    /// The corner with the lowest x and z, at height 0. Only for a valid tile.
    [[nodiscard]] wire::WorldPosition corner() const;

    /// False for other levels, and beyond the last sector.
    [[nodiscard]] bool is_valid() const;

    [[nodiscard]] auto operator<=>(const OverviewTileId&) const = default;

    std::uint8_t level = kNear;
    std::int64_t x = 0;
    std::int64_t z = 0;
};

}  // namespace vw
