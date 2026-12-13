#include <VWShared/Terrain/TerrainChunk.hpp>

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace vw {

TerrainChunk::TerrainChunk(const globe::PieceId& id, std::uint32_t version,
                           std::vector<std::int32_t> heights,
                           std::shared_ptr<const WaterSheet> water)
    : id_(id), version_(version), heights_(std::move(heights)), water_(std::move(water)) {
    const auto is_in_range = [](std::int32_t height) {
        return height >= -kMaxHeightCentimetres && height <= kMaxHeightCentimetres;
    };
    if (heights_.size() != kSampleCount || !std::ranges::all_of(heights_, is_in_range)) {
        throw std::invalid_argument("these are not the heights of a terrain chunk");
    }
    if (water_ && water_->side() != kWaterSamplesPerSide) {
        throw std::invalid_argument("this is not the water of a terrain chunk");
    }
}

}  // namespace vw
