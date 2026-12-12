#include <VWShared/Terrain/TerrainChunk.hpp>

#include <algorithm>
#include <cmath>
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

float TerrainChunk::height_at(float x, float z) const {
    constexpr auto kLastCell = static_cast<float>(kSamplesPerSide - 2);
    const auto left = std::clamp(std::floor(x), 0.0F, kLastCell);
    const auto near = std::clamp(std::floor(z), 0.0F, kLastCell);
    const auto across = std::clamp(x - left, 0.0F, 1.0F);
    const auto along = std::clamp(z - near, 0.0F, 1.0F);
    const auto column = static_cast<std::size_t>(left);
    const auto row = static_cast<std::size_t>(near);

    const auto near_right = sample(column + 1, row);
    const auto far_left = sample(column, row + 1);
    if (across + along < 1.0F) {
        const auto corner = sample(column, row);
        return corner + (near_right - corner) * across + (far_left - corner) * along;
    }
    const auto corner = sample(column + 1, row + 1);
    return corner + (far_left - corner) * (1.0F - across) + (near_right - corner) * (1.0F - along);
}

}  // namespace vw
