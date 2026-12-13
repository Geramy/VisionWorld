#pragma once

#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Terrain/OverviewTile.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::client {

/// How far the player sees land, and how finely.
class FarSight {
public:
    /// Within this, with the tiles of OverviewTile::kNear.
    static constexpr float kNearMetres = 3'000.0F;
    /// And this far with those of OverviewTile::kFar. The sky is drawn 12 km away.
    static constexpr float kFarMetres = 11'000.0F;

    [[nodiscard]] static float metres_of(std::uint8_t level) {
        return level == OverviewTile::kNear ? kNearMetres : kFarMetres;
    }

    /// How many cells of a tile each drawn one is wide, `metres` away. This decides how
    /// many triangles there are; FarMesh has lists for 1, 2 and 4.
    [[nodiscard]] static std::size_t cell_at(std::uint8_t level, float metres) {
        if (level == OverviewTile::kNear) {
            return metres < 1'000.0F ? 1 : 2;
        }
        return metres < 6'000.0F ? 1 : 2;
    }

    /// The tiles in sight from `here`: first the coarse ones, so that there is soon
    /// something to see, and of each size the nearest first.
    [[nodiscard]] static std::vector<globe::PieceId> tiles_around(const wire::WorldPosition& here);

    /// Tiles of one size that come closer to `middle` than `metres`, the ones nearest to
    /// it first.
    [[nodiscard]] static std::vector<globe::PieceId> tiles_within(
        float metres, const wire::WorldPosition& middle, std::uint8_t level);
};

}  // namespace vw::client
