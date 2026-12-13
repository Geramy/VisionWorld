#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <vector>

namespace vw {

/// Rivers and lakes above the sea, on a square of land. Every few steps it has the level
/// of the water, also a little way into the banks, so that the land decides where the shore
/// is. It does not follow the land: whoever digs beside a river floods only what lies there.
class WaterSheet {
public:
    /// Where there is no water.
    static constexpr std::int32_t kNone = std::numeric_limits<std::int32_t>::min();

    /// `levels` are in the unit of the land's heights, row after row from the lowest z.
    /// Throws std::invalid_argument when there are not side * side of them, or when one is
    /// out of range.
    WaterSheet(std::size_t side, std::vector<std::int32_t> levels);

    [[nodiscard]] std::size_t side() const { return side_; }
    [[nodiscard]] std::span<const std::int32_t> levels() const { return levels_; }

    /// The level so many steps from the corner, or kNone.
    [[nodiscard]] std::int32_t sample(std::size_t x, std::size_t z) const {
        return levels_[z * side_ + x];
    }

    /// True when there is water in the cell between (x, z) and the next ones.
    [[nodiscard]] bool covers(std::size_t x, std::size_t z) const {
        return sample(x, z) != kNone && sample(x + 1, z) != kNone && sample(x, z + 1) != kNone &&
               sample(x + 1, z + 1) != kNone;
    }

    /// The level anywhere, in steps from the corner. Each cell is two flat triangles, cut
    /// like those of the land.
    [[nodiscard]] std::optional<float> level_at(float x, float z) const;

private:
    std::size_t side_;
    std::vector<std::int32_t> levels_;
};

}  // namespace vw
