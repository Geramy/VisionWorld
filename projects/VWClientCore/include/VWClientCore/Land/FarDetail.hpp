#pragma once

#include <VWClientCore/Land/FarMesh.hpp>
#include <VWShared/Terrain/OverviewTile.hpp>

#include <array>
#include <cstddef>

namespace vw::client {

/// From how far away a block of a far tile looks the same with wider cells. Flat land needs few triangles
/// and a ridge many. Light and colors do not count, as the pixels have a picture of all heights and slopes.
class FarDetail {
public:
    /// So much of the distance is as wide as a pixel in the middle of the view of a headset, which has
    /// 32 of them for a degree.
    static constexpr float kPixel = 0.00055F;

    /// In metres, for cells that are 1, 2, 4, 8 and 16 wide. Nearer than that the block needs finer ones.
    using Block = std::array<float, FarMesh::kWidths>;

    /// Takes some milliseconds.
    [[nodiscard]] static std::array<Block, FarMesh::kBlocks> of(const OverviewTile& tile);

    /// The widest cells that look right from so many metres away.
    [[nodiscard]] static std::size_t cell_for(const Block& block, float metres);
    /// How far one can go from there until that may change.
    [[nodiscard]] static float way_left(const Block& block, float metres);
};

}  // namespace vw::client
