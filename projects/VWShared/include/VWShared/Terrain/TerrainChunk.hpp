#pragma once

#include <VWShared/Terrain/TerrainChunkId.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace vw {

/// The sea covers all land below this.
inline constexpr float kSeaLevelMetres = -18.0F;

/// One square of land: a height for every metre, its edges shared with the
/// neighbours.
class TerrainChunk {
public:
    static constexpr std::size_t kSamplesPerSide = TerrainChunkId::kSizeMetres + 1;
    static constexpr std::size_t kSampleCount = kSamplesPerSide * kSamplesPerSide;
    /// 15 km up or down.
    static constexpr std::int32_t kMaxHeightCentimetres = 1'500'000;

    /// `heights` are centimetres, row after row from the lowest z. Throws
    /// std::invalid_argument when there are not kSampleCount of them, or when one
    /// is out of range.
    TerrainChunk(const TerrainChunkId& id, std::uint32_t version, std::vector<std::int32_t> heights);

    [[nodiscard]] const TerrainChunkId& id() const { return id_; }

    /// Grows when someone reshapes the land.
    [[nodiscard]] std::uint32_t version() const { return version_; }

    [[nodiscard]] std::span<const std::int32_t> heights() const { return heights_; }

    /// The height in metres at whole metres from the chunk's corner.
    [[nodiscard]] float sample(std::size_t x, std::size_t z) const {
        return static_cast<float>(heights_[z * kSamplesPerSide + x]) / 100.0F;
    }

    /// The height anywhere in the chunk, in metres from its corner. Each square
    /// metre is two flat triangles that meet on the line from its corner at the
    /// highest z to its corner at the highest x. Draw the same two.
    [[nodiscard]] float height_at(float x, float z) const {
        return height_between(x, z, [this](auto column, auto row) { return sample(column, row); });
    }

    /// The same from `sample(x, z)` alone, which is asked for three corners only.
    template <typename Sample>
    [[nodiscard]] static float height_between(float x, float z, const Sample& sample) {
        constexpr auto kLastCell = static_cast<float>(kSamplesPerSide - 2);
        const auto left = std::clamp(std::floor(x), 0.0F, kLastCell);
        const auto near = std::clamp(std::floor(z), 0.0F, kLastCell);
        const auto across = std::clamp(x - left, 0.0F, 1.0F);
        const auto along = std::clamp(z - near, 0.0F, 1.0F);
        const auto column = static_cast<std::size_t>(left);
        const auto row = static_cast<std::size_t>(near);

        const float near_right = sample(column + 1, row);
        const float far_left = sample(column, row + 1);
        if (across + along < 1.0F) {
            const float corner = sample(column, row);
            return corner + (near_right - corner) * across + (far_left - corner) * along;
        }
        const float corner = sample(column + 1, row + 1);
        return corner + (far_left - corner) * (1.0F - across) +
               (near_right - corner) * (1.0F - along);
    }

private:
    TerrainChunkId id_;
    std::uint32_t version_;
    std::vector<std::int32_t> heights_;
};

}  // namespace vw
