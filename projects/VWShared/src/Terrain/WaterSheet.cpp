#include <VWShared/Terrain/WaterSheet.hpp>

#include <VWShared/Terrain/TerrainChunk.hpp>

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace vw {

WaterSheet::WaterSheet(std::size_t side, std::vector<std::int32_t> levels)
    : side_(side), levels_(std::move(levels)) {
    const auto is_in_range = [](std::int32_t level) {
        return level == kNone || (level >= -TerrainChunk::kMaxHeightCentimetres &&
                                  level <= TerrainChunk::kMaxHeightCentimetres);
    };
    if (side_ < 2 || levels_.size() != side_ * side_ || !std::ranges::all_of(levels_, is_in_range)) {
        throw std::invalid_argument("these are not the levels of a sheet of water");
    }
}

std::optional<float> WaterSheet::level_at(float x, float z) const {
    const auto last = static_cast<float>(side_ - 2);
    const auto column = static_cast<std::size_t>(std::clamp(std::floor(x), 0.0F, last));
    const auto row = static_cast<std::size_t>(std::clamp(std::floor(z), 0.0F, last));
    if (!covers(column, row)) {
        return std::nullopt;
    }
    return TerrainChunk::height_between(
        x - static_cast<float>(column), z - static_cast<float>(row),
        [&](std::size_t east, std::size_t south) {
            return static_cast<float>(sample(column + east, row + south));
        });
}

}  // namespace vw
