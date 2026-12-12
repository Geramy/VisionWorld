#pragma once

#include <VWLand/Geometry/Tile.hpp>

#include <cstdint>
#include <optional>

namespace vw::land {

/// The tiles under a box, counted from the world's origin across cities, with both
/// ends included. A box that only touches a border does not reach over it.
struct GroundBox {
    /// Enough for a giant or a ship, and small enough to check at once.
    static constexpr float kMaxHalfMetres = 1024.0F;

    /// From `half_x` metres west of `centre` to `half_x` metres east of it, and the
    /// same along z. Empty when the numbers make no sense or the box is too large.
    [[nodiscard]] static std::optional<GroundBox> around(const wire::WorldPosition& centre,
                                                         float half_x, float half_z);

    std::int64_t low_x = 0;
    std::int64_t low_z = 0;
    std::int64_t high_x = 0;
    std::int64_t high_z = 0;
};

}  // namespace vw::land
