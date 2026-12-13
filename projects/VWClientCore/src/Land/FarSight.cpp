#include <VWClientCore/Land/FarSight.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {

std::vector<OverviewTileId> FarSight::tiles_around(const wire::WorldPosition& here) {
    auto tiles = tiles_within(kFarMetres, here, OverviewTileId::kFar);
    const auto near = tiles_within(kNearMetres, here, OverviewTileId::kNear);
    tiles.insert(tiles.end(), near.begin(), near.end());
    return tiles;
}

std::vector<OverviewTileId> FarSight::tiles_within(float metres, const wire::WorldPosition& middle,
                                                   std::uint8_t level) {
    const auto under = OverviewTileId::containing(level, middle);
    const auto size = static_cast<float>(under.sectors_per_side()) * kSectorSizeMetres;
    const auto tiles_away = static_cast<std::int64_t>(std::ceil(metres / size));
    struct Near {
        OverviewTileId tile;
        float metres;
    };
    std::vector<Near> found;
    for (auto z = under.z - tiles_away; z <= under.z + tiles_away; ++z) {
        for (auto x = under.x - tiles_away; x <= under.x + tiles_away; ++x) {
            const OverviewTileId tile{.level = level, .x = x, .z = z};
            if (!tile.is_valid()) {
                continue;
            }
            const auto corner = offset_between(middle, tile.corner());
            const auto near_x = std::clamp(0.0F, corner.x(), corner.x() + size);
            const auto near_z = std::clamp(0.0F, corner.z(), corner.z() + size);
            if (std::hypot(near_x, near_z) < metres) {
                found.push_back({tile, std::hypot(corner.x() + size / 2, corner.z() + size / 2)});
            }
        }
    }
    std::ranges::stable_sort(found, {}, &Near::metres);
    std::vector<OverviewTileId> tiles;
    for (const auto& [tile, away] : found) {
        tiles.push_back(tile);
    }
    return tiles;
}

}  // namespace vw::client
