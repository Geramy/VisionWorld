#pragma once

#include <VWClientCore/Land/LandMesh.hpp>
#include <VWShared/Terrain/OverviewTile.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::client {

/// How tiles of far land are drawn. A tile is cut into blocks, each as large as one piece
/// of the next finer land: a chunk, or a tile of OverviewTileId::kNear. So what is there
/// more finely can be left out.
class FarMesh {
public:
    static constexpr std::size_t kPointsPerSide = OverviewTile::kSamplesPerSide;
    static constexpr std::size_t kBlocksPerSide = 8;
    static constexpr std::size_t kBlocks = kBlocksPerSide * kBlocksPerSide;
    static constexpr std::size_t kCellsPerBlock = (kPointsPerSide - 1) / kBlocksPerSide;

    /// A point with this bit in its number hangs below the one without. Such skirts close
    /// the gaps beside land with other cells.
    static constexpr std::uint32_t kHangs = 0x8000;

    /// The lowest and the highest place of a block in metres, without its skirts.
    struct Reach {
        float lowest = 0.0F;
        float highest = 0.0F;
    };

    /// Row after row from the lowest z.
    [[nodiscard]] static std::vector<LandVertex> points(const OverviewTile& tile);
    [[nodiscard]] static std::array<Reach, kBlocks> reaches(const OverviewTile& tile);

    /// Three points for each triangle, as many for every block, the blocks row after row.
    /// `cell` is 1, 2, 4, 8 or 16 and says how many cells of the tile each drawn one is wide.
    [[nodiscard]] static std::vector<std::uint16_t> triangles(std::size_t cell);
    [[nodiscard]] static constexpr std::size_t indices_per_block(std::size_t cell) {
        const auto cells = kCellsPerBlock / cell;
        return 6 * cells * (cells + 4);
    }

    /// Calls `draw(cell, first, count)` for blocks in a row that are drawn alike, where
    /// `cell_of(block)` is the size of their cells, or 0 to leave a block out.
    template <typename CellOf, typename Draw>
    static void each_run(const CellOf& cell_of, const Draw& draw) {
        std::size_t first = 0;
        std::size_t cell = 0;
        for (std::size_t block = 0; block <= kBlocks; ++block) {
            const auto next = block < kBlocks ? std::size_t{cell_of(block)} : std::size_t{0};
            if (next == cell) {
                continue;
            }
            if (cell != 0) {
                draw(cell, first, block - first);
            }
            first = block;
            cell = next;
        }
    }
};

}  // namespace vw::client
