#pragma once

#include <VWClientCore/Land/FarMesh.hpp>
#include <VWShared/Terrain/OverviewTile.hpp>

#include <array>
#include <cstddef>

namespace vw::client {

/// How much of the land is lost when a block of a far tile is drawn with wider cells. Flat land
/// loses nothing, so it needs few triangles; a ridge needs many.
class FarDetail {
public:
    /// The cells of FarMesh: 1, 2, 4, 8 and 16 of the tile.
    static constexpr std::size_t kSizes = 5;

    /// The most that any place of the block is off.
    struct Loss {
        float metres = 0.0F;
        /// Metres for each metre along the ground. That is what the light shows.
        float rise = 0.0F;
        /// Of the change from sand to grass, where all of it is 1.
        float sand = 0.0F;
    };
    using Block = std::array<Loss, kSizes>;

    [[nodiscard]] static std::array<Block, FarMesh::kBlocks> of(const OverviewTile& tile);

    /// The widest cells, from `finest` on, with which the block looks the same from so many
    /// metres away. `cell_metres` is the size of the cells of the tile.
    [[nodiscard]] static std::size_t cell_for(const Block& block, std::size_t finest, float cell_metres,
                                              float metres_away);
};

}  // namespace vw::client
