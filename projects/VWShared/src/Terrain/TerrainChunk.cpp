#include <VWShared/Terrain/TerrainChunk.hpp>

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace vw {

TerrainChunk::TerrainChunk(const TerrainChunkId& id, std::uint32_t version,
                           std::vector<std::int32_t> heights)
    : id_(id), version_(version), heights_(std::move(heights)) {
    const auto is_in_range = [](std::int32_t height) {
        return height >= -kMaxHeightCentimetres && height <= kMaxHeightCentimetres;
    };
    if (heights_.size() != kSampleCount || !std::ranges::all_of(heights_, is_in_range)) {
        throw std::invalid_argument("these are not the heights of a terrain chunk");
    }
}

}  // namespace vw
