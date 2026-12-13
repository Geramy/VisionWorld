#include <VWClientCore/Land/FarMesh.hpp>

#include <algorithm>

namespace vw::client {
namespace {

constexpr auto kSide = FarMesh::kPointsPerSide;

/// Metres it climbs for each metre at point `i` of a line of them. At the ends it follows
/// the curve, so that the light changes evenly from tile to tile without knowing the other.
template <typename Height>
float rise(const Height& height, std::size_t i, float step) {
    if (i == 0) {
        return (-3.0F * height(0) + 4.0F * height(1) - height(2)) / (2.0F * step);
    }
    if (i == kSide - 1) {
        return (3.0F * height(i) - 4.0F * height(i - 1) + height(i - 2)) / (2.0F * step);
    }
    return (height(i + 1) - height(i - 1)) / (2.0F * step);
}

void add(std::vector<std::uint16_t>& list, const std::array<std::size_t, 6>& corners) {
    for (const auto corner : corners) {
        list.push_back(static_cast<std::uint16_t>(corner));
    }
}

}  // namespace

std::vector<LandVertex> FarMesh::points(const OverviewTile& tile) {
    const auto step = static_cast<float>(tile.id().cell_metres());
    std::vector<LandVertex> points;
    points.reserve(kSide * kSide);
    for (std::size_t z = 0; z < kSide; ++z) {
        for (std::size_t x = 0; x < kSide; ++x) {
            points.push_back({tile.sample(x, z),
                              rise([&](std::size_t i) { return tile.sample(i, z); }, x, step),
                              rise([&](std::size_t i) { return tile.sample(x, i); }, z, step)});
        }
    }
    return points;
}

std::array<FarMesh::Reach, FarMesh::kBlocks> FarMesh::reaches(const OverviewTile& tile) {
    std::array<Reach, kBlocks> reaches{};
    for (std::size_t block = 0; block < kBlocks; ++block) {
        const auto left = block % kBlocksPerSide * kCellsPerBlock;
        const auto top = block / kBlocksPerSide * kCellsPerBlock;
        auto& [lowest, highest] = reaches[block];
        lowest = highest = tile.sample(left, top);
        for (auto z = top; z <= top + kCellsPerBlock; ++z) {
            for (auto x = left; x <= left + kCellsPerBlock; ++x) {
                lowest = std::min(lowest, tile.sample(x, z));
                highest = std::max(highest, tile.sample(x, z));
            }
        }
    }
    return reaches;
}

std::vector<std::uint16_t> FarMesh::ground(std::size_t cell) {
    static_assert(kPointsPerBlockSide * kPointsPerBlockSide <= kAlongSide);
    std::vector<std::uint16_t> list;
    for (std::size_t z = 0; z < kCellsPerBlock; z += cell) {
        for (std::size_t x = 0; x < kCellsPerBlock; x += cell) {
            const auto here = z * kPointsPerBlockSide + x;
            const auto south = here + cell * kPointsPerBlockSide;
            add(list, {here, south, here + cell, here + cell, south, south + cell});
        }
    }
    return list;
}

std::vector<std::uint16_t> FarMesh::skirt(std::size_t cell) {
    std::vector<std::uint16_t> list;
    for (std::size_t i = 0; i < kCellsPerBlock; i += cell) {
        const auto from = i | kAlongSide;
        const auto to = (i + cell) | kAlongSide;
        add(list, {from, from | kHangs, to, to, from | kHangs, to | kHangs});
    }
    return list;
}

}  // namespace vw::client
