#include <VWClientCore/Land/FarDetail.hpp>

#include <VWClientCore/Land/FarSight.hpp>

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

/// The level of the sea, or of the river or lake there.
float water_at(const OverviewTile& tile, std::size_t x, std::size_t z) {
    const auto& water = tile.water();
    if (water == nullptr) {
        return kSeaLevelMetres;
    }
    const auto step = (kSide - 1) / (water->side() - 1);
    const auto level = water->sample(x / step, z / step);
    return level == WaterSheet::kNone ? kSeaLevelMetres
                                      : static_cast<float>(level) * OverviewTile::height_unit(tile.id().level);
}

/// How many metres any place of a block is off with such cells, at most.
float most_off(const OverviewTile& tile, std::size_t left, std::size_t top, std::size_t cell) {
    /// On flat land a shore moves by many times the metres by which the land is off.
    constexpr float kShore = 8.0F;
    constexpr auto kLast = FarMesh::kCellsPerBlock;
    float most = 0.0F;
    for (std::size_t z = 0; z <= kLast; ++z) {
        for (std::size_t x = 0; x <= kLast; ++x) {
            // The last line of points belongs to the cell before it.
            const auto column = std::min(x / cell * cell, kLast - cell);
            const auto row = std::min(z / cell * cell, kLast - cell);
            const auto corner = [&](std::size_t east, std::size_t south) {
                return tile.sample(left + column + east * cell, top + row + south * cell);
            };
            const auto height = tile.sample(left + x, top + z);
            const auto shown = drawn(corner, static_cast<float>(x - column) / static_cast<float>(cell),
                                     static_cast<float>(z - row) / static_cast<float>(cell));
            const auto water = water_at(tile, left + x, top + z);
            const bool is_shore = (height > water) != (shown > water);
            most = std::max(most, std::abs(shown - height) * (is_shore ? kShore : 1.0F));
        }
    }
    return most;
}

FarDetail::Block block_of(const OverviewTile& tile, std::size_t left, std::size_t top) {
    /// Nobody sees half a pixel.
    constexpr float kMostOff = 0.5F * FarDetail::kPixel;
    /// The air between land and eye is worked out at the corners, so they must not lie too far apart.
    constexpr float kAir = 6.0F;
    FarDetail::Block block{};
    for (std::size_t width = 1; width < block.size(); ++width) {
        const auto cell = std::size_t{1} << width;
        const auto wide = static_cast<float>(cell) * static_cast<float>(tile.id().cell_metres());
        block[width] = std::max(most_off(tile, left, top, cell) / kMostOff, kAir * wide);
    }
    block[1] = std::min(block[1], FarSight::wide_from(tile.id().level));
    return block;
}

}  // namespace

std::array<FarDetail::Block, FarMesh::kBlocks> FarDetail::of(const OverviewTile& tile) {
    std::array<Block, FarMesh::kBlocks> blocks{};
    for (std::size_t block = 0; block < FarMesh::kBlocks; ++block) {
        blocks[block] = block_of(tile, block % FarMesh::kBlocksPerSide * FarMesh::kCellsPerBlock,
                                 block / FarMesh::kBlocksPerSide * FarMesh::kCellsPerBlock);
    }
    return blocks;
}

std::size_t FarDetail::cell_for(const Block& block, float metres) {
    auto width = block.size() - 1;
    while (width > 0 && metres < block[width]) {
        --width;
    }
    return std::size_t{1} << width;
}

float FarDetail::way_left(const Block& block, float metres) {
    auto way = std::abs(metres - block[1]);
    for (std::size_t width = 2; width < block.size(); ++width) {
        way = std::min(way, std::abs(metres - block[width]));
    }
    return way;
}

}  // namespace vw::client
