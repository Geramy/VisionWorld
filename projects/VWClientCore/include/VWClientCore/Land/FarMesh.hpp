#pragma once

#include <VWClientCore/Land/LandMesh.hpp>
#include <VWShared/Terrain/OverviewTile.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::client {

/// How tiles of far land are drawn. A tile is cut into blocks, each as large as one piece
/// of the next finer land: a chunk, or a tile of OverviewTile::kNear. So what is there
/// more finely can be left out. All blocks share the same few lists of triangles.
class FarMesh {
public:
    static constexpr std::size_t kPointsPerSide = OverviewTile::kSamplesPerSide;
    static constexpr std::size_t kBlocksPerSide = 8;
    static constexpr std::size_t kBlocks = kBlocksPerSide * kBlocksPerSide;
    static constexpr std::size_t kCellsPerBlock = (kPointsPerSide - 1) / kBlocksPerSide;
    static constexpr std::size_t kPointsPerBlockSide = kCellsPerBlock + 1;
    /// The widest cells that are drawn, in cells of the tile. The others are 1, 2, 4 and 8 wide.
    static constexpr std::size_t kWidest = kCellsPerBlock;
    static constexpr std::size_t kWidths = 5;

    /// With this bit a number counts the points along a side of the block, not all points in it.
    static constexpr std::uint16_t kAlongSide = 0x4000;
    /// A point with this bit in its number hangs below the one without.
    static constexpr std::uint16_t kHangs = 0x8000;

    /// The lowest and the highest place of a block in metres, without its skirts.
    struct Reach {
        float lowest = 0.0F;
        float highest = 0.0F;
    };

    /// Row after row from the lowest z.
    [[nodiscard]] static std::vector<LandVertex> points(const OverviewTile& tile);
    [[nodiscard]] static std::array<Reach, kBlocks> reaches(const OverviewTile& tile);

    /// The ground of one block, three points for each triangle, row after row from the lowest z.
    /// `cell` is 1, 2, 4, 8 or 16 and says how many cells of the tile each drawn one is wide.
    [[nodiscard]] static std::vector<std::uint16_t> ground(std::size_t cell);
    /// What hangs down from one side of a block. It closes the gap to land with other cells.
    [[nodiscard]] static std::vector<std::uint16_t> skirt(std::size_t cell);

    /// Calls `draw(first, count)` for blocks in a row of which `is_drawn(block)` says yes.
    template <typename IsDrawn, typename Draw>
    static void each_run(const IsDrawn& is_drawn, const Draw& draw) {
        std::size_t first = 0;
        while (first < kBlocks) {
            auto next = first;
            while (next < kBlocks && is_drawn(next)) {
                ++next;
            }
            if (next > first) {
                draw(first, next - first);
            }
            first = next + 1;
        }
    }
};

}  // namespace vw::client
