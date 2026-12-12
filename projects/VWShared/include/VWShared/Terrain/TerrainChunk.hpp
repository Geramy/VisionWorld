#pragma once

#include <VWShared/Terrain/TerrainChunkId.hpp>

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
    [[nodiscard]] float height_at(float x, float z) const;

private:
    TerrainChunkId id_;
    std::uint32_t version_;
    std::vector<std::int32_t> heights_;
};

}  // namespace vw
