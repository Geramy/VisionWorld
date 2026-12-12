#include <VWShared/Terrain/OverviewTileId.hpp>

#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Terrain/TerrainChunkId.hpp>

#include <limits>

namespace vw {
namespace {

using Sector = std::numeric_limits<std::int32_t>;

static_assert((TerrainChunkId::kSizeMetres << OverviewTileId::kNear) ==
              static_cast<std::int64_t>(kSectorSizeMetres));
static_assert((TerrainChunkId::kSizeMetres << OverviewTileId::kFar) ==
              static_cast<std::int64_t>(kSectorSizeMetres) * 8);

/// Rounds down, also below zero.
std::int64_t tile_of(std::int32_t sector, std::int64_t sectors) {
    const std::int64_t wide = sector;
    return (wide - (wide < 0 ? sectors - 1 : 0)) / sectors;
}

}  // namespace

OverviewTileId OverviewTileId::containing(std::uint8_t level, const wire::WorldPosition& position) {
    OverviewTileId id{.level = level};
    id.x = tile_of(position.sector_x(), id.sectors_per_side());
    id.z = tile_of(position.sector_z(), id.sectors_per_side());
    return id;
}

wire::WorldPosition OverviewTileId::corner() const {
    return {static_cast<std::int32_t>(x * sectors_per_side()),
            static_cast<std::int32_t>(z * sectors_per_side()), wire::Vec3{0, 0, 0}};
}

bool OverviewTileId::is_valid() const {
    const auto first = Sector::min() / sectors_per_side();
    const auto last = Sector::max() / sectors_per_side();
    return (level == kNear || level == kFar) && x >= first && x <= last && z >= first && z <= last;
}

}  // namespace vw
