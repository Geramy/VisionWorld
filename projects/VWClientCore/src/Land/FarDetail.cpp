#include <VWClientCore/Land/FarDetail.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

constexpr auto kSide = FarMesh::kPointsPerSide;

/// What the two triangles of a cell of FarMesh show at a place in it. `u` and `v` go from 0 to 1.
template <typename Corner>
float drawn(const Corner& corner, float u, float v) {
    if (u + v <= 1.0F) {
        return corner(0, 0) + (corner(1, 0) - corner(0, 0)) * u + (corner(0, 1) - corner(0, 0)) * v;
    }
    return corner(1, 1) + (corner(0, 1) - corner(1, 1)) * (1.0F - u) + (corner(1, 0) - corner(1, 1)) * (1.0F - v);
}

/// How much grass there is so many metres above the sea; see GroundMix.h.
float grass_at(float height) {
    return std::clamp((height - kSeaLevelMetres - 2.0F) / 2.0F, 0.0F, 1.0F);
}

FarDetail::Loss loss_of(const std::vector<LandVertex>& points, std::size_t left, std::size_t top, std::size_t cell) {
    FarDetail::Loss most;
    for (std::size_t z = 0; z <= FarMesh::kCellsPerBlock; ++z) {
        for (std::size_t x = 0; x <= FarMesh::kCellsPerBlock; ++x) {
            // The last line of points belongs to the cell before it.
            const auto column = std::min(x / cell * cell, FarMesh::kCellsPerBlock - cell);
            const auto row = std::min(z / cell * cell, FarMesh::kCellsPerBlock - cell);
            const auto u = static_cast<float>(x - column) / static_cast<float>(cell);
            const auto v = static_cast<float>(z - row) / static_cast<float>(cell);
            const auto off = [&](const auto& what) {
                const auto corner = [&](std::size_t east, std::size_t south) {
                    return what(points[(top + row + south * cell) * kSide + left + column + east * cell]);
                };
                return std::abs(drawn(corner, u, v) - what(points[(top + z) * kSide + left + x]));
            };
            most.metres = std::max(most.metres, off([](const auto& point) { return point.height; }));
            most.rise = std::max({most.rise, off([](const auto& point) { return point.rise_x; }),
                                  off([](const auto& point) { return point.rise_z; })});
            most.sand = std::max(most.sand, off([](const auto& point) { return grass_at(point.height); }));
        }
    }
    return most;
}

}  // namespace

std::array<FarDetail::Block, FarMesh::kBlocks> FarDetail::of(const OverviewTile& tile) {
    const auto points = FarMesh::points(tile);
    std::array<Block, FarMesh::kBlocks> blocks{};
    for (std::size_t block = 0; block < FarMesh::kBlocks; ++block) {
        const auto left = block % FarMesh::kBlocksPerSide * FarMesh::kCellsPerBlock;
        const auto top = block / FarMesh::kBlocksPerSide * FarMesh::kCellsPerBlock;
        for (std::size_t size = 1; size < kSizes; ++size) {
            blocks[block][size] = loss_of(points, left, top, std::size_t{1} << size);
        }
    }
    return blocks;
}

std::size_t FarDetail::cell_for(const Block& block, std::size_t finest, float cell_metres, float metres_away) {
    /// So much of the distance is as wide as half a pixel in the middle of the view of a headset, which has 32
    /// of them for a degree.
    constexpr float kHalfPixel = 0.00027F;
    /// In halves of a pixel. Nobody sees the light within such small cells.
    constexpr float kSmallPixels = 8.0F;
    /// And this little changes it by less than one part in fifty.
    constexpr float kRise = 0.03F;
    constexpr float kSand = 0.1F;
    auto widest = finest;
    for (std::size_t size = 0; size < kSizes; ++size) {
        const auto cell = std::size_t{1} << size;
        const auto half_pixel = kHalfPixel * metres_away;
        const bool is_small = static_cast<float>(cell) * cell_metres < kSmallPixels * half_pixel;
        if (cell > finest && block[size].metres < half_pixel && (is_small || (block[size].rise < kRise && block[size].sand < kSand))) {
            widest = cell;
        }
    }
    return widest;
}

}  // namespace vw::client
