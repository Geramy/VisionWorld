#include <VWShared/Terrain/OverviewTile.hpp>

#include <stdexcept>
#include <utility>

namespace vw {

OverviewTile::OverviewTile(const OverviewTileId& id, std::uint32_t version,
                           std::vector<std::int32_t> heights)
    : id_(id), version_(version), heights_(std::move(heights)) {
    if (heights_.size() != TerrainChunk::kSampleCount) {
        throw std::invalid_argument("these are not the heights of an overview tile");
    }
}

}  // namespace vw
