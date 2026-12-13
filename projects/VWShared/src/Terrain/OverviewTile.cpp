#include <VWShared/Terrain/OverviewTile.hpp>

#include <stdexcept>
#include <utility>

namespace vw {

OverviewTile::OverviewTile(const globe::PieceId& id, std::uint32_t version,
                           std::vector<std::int32_t> heights,
                           std::shared_ptr<const WaterSheet> water)
    : id_(id), version_(version), heights_(std::move(heights)), water_(std::move(water)) {
    if (heights_.size() != TerrainChunk::kSampleCount) {
        throw std::invalid_argument("these are not the heights of an overview tile");
    }
    if (water_ && water_->side() != TerrainChunk::kWaterSamplesPerSide) {
        throw std::invalid_argument("this is not the water of an overview tile");
    }
}

}  // namespace vw
