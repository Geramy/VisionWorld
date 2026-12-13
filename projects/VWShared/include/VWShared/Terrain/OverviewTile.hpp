#pragma once

#include <VWShared/Globe/PieceId.hpp>
#include <VWShared/Terrain/TerrainChunk.hpp>
#include <VWShared/Terrain/WaterSheet.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <vector>

namespace vw {

/// A coarser piece of land, as seen from far away or from far above. Its edges are shared
/// with the neighbours.
class OverviewTile {
public:
    /// Cells of about 8 m, so a tile is about as large as a city.
    static constexpr std::uint8_t kNear = globe::PieceId::kFinest - 3;
    /// Cells of about 64 m, for a look at many cities.
    static constexpr std::uint8_t kFar = globe::PieceId::kFinest - 6;

    static constexpr std::size_t kSamplesPerSide = TerrainChunk::kSamplesPerSide;

    /// `heights` are in height_unit(), row after row from the lowest z. Throws
    /// std::invalid_argument when there are not as many as in a chunk. `water` has a level
    /// for every few of them as that of a chunk has, in the same unit, or is null when there is none but the sea.
    OverviewTile(const globe::PieceId& id, std::uint32_t version, std::vector<std::int32_t> heights,
                 std::shared_ptr<const WaterSheet> water = nullptr);

    /// About as many centimetres as there are metres between two heights. Finer would only
    /// take more bytes, as nobody can see it from there.
    [[nodiscard]] static float height_unit(std::uint8_t level) {
        return static_cast<float>(1U << (globe::PieceId::kFinest - level)) / 100.0F;
    }

    [[nodiscard]] const globe::PieceId& id() const { return id_; }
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
    globe::PieceId id_;
    std::uint32_t version_;
    std::vector<std::int32_t> heights_;
    std::shared_ptr<const WaterSheet> water_;
};

}  // namespace vw
