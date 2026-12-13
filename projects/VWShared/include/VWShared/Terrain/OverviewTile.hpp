#pragma once

#include <VWShared/Terrain/OverviewTileId.hpp>
#include <VWShared/Terrain/TerrainChunk.hpp>
#include <VWShared/Terrain/WaterSheet.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <vector>

namespace vw {

/// A square of the world seen from far above: only every so many metres a height, its
/// edges shared with the neighbours.
class OverviewTile {
public:
    static constexpr std::size_t kSamplesPerSide = TerrainChunk::kSamplesPerSide;

    /// `heights` are in height_unit(), row after row from the lowest z. Throws
    /// std::invalid_argument when there are not as many as in a chunk. `water` has a level
    /// for each of them in the same unit, or is null when there is none but the sea.
    OverviewTile(const OverviewTileId& id, std::uint32_t version, std::vector<std::int32_t> heights,
                 std::shared_ptr<const WaterSheet> water = nullptr);

    /// As many centimetres as there are metres between two heights. Finer would only
    /// take more bytes, as nobody can see it from there.
    [[nodiscard]] static float height_unit(std::uint8_t level) {
        return static_cast<float>(1U << level) / 100.0F;
    }

    [[nodiscard]] const OverviewTileId& id() const { return id_; }
    /// Grows when someone reshapes the land under it.
    [[nodiscard]] std::uint32_t version() const { return version_; }
    [[nodiscard]] std::span<const std::int32_t> heights() const { return heights_; }

    /// The height in metres, so many steps from the corner.
    [[nodiscard]] float sample(std::size_t x, std::size_t z) const {
        return static_cast<float>(heights_[z * kSamplesPerSide + x]) * height_unit(id_.level);
    }

    /// Null when there is none but the sea.
    [[nodiscard]] const std::shared_ptr<const WaterSheet>& water() const { return water_; }

private:
    OverviewTileId id_;
    std::uint32_t version_;
    std::vector<std::int32_t> heights_;
    std::shared_ptr<const WaterSheet> water_;
};

}  // namespace vw
