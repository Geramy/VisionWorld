#include <VWClientCore/Land/FarMesh.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <utility>
#include <vector>

namespace vw::client {
namespace {

constexpr auto kSide = FarMesh::kPointsPerSide;

class FarMeshTest : public testing::Test {
protected:
    static constexpr globe::PieceId kTile{.patch = 3, .level = OverviewTile::kNear, .column = 70, .row = 900};

    /// Land that rises by 4 m from column to column.
    static OverviewTile hill() {
        std::vector<std::int32_t> heights;
        for (std::size_t i = 0; i < TerrainChunk::kSampleCount; ++i) {
            const auto metres = static_cast<float>(i % kSide) * 4.0F;
            heights.push_back(static_cast<std::int32_t>(
                std::lround(metres / OverviewTile::height_unit(OverviewTile::kNear))));
        }
        return {kTile, 1, std::move(heights)};
    }

    static bool hangs(std::uint16_t point) { return (point & FarMesh::kHangs) != 0; }
};

TEST_F(FarMeshTest, TheSlopeIsRightUpToTheEdge) {
    const auto points = FarMesh::points(hill());
    ASSERT_EQ(points.size(), kSide * kSide);
    for (const auto& point : points) {
        ASSERT_NEAR(point.rise_x, 4.0 / kTile.cell_metres(), 1e-3);
        ASSERT_NEAR(point.rise_z, 0.0F, 1e-3F);
    }
}

TEST_F(FarMeshTest, TheGroundCoversTheWholeBlockOnceWithAnyCells) {
    constexpr auto kBlockSide = static_cast<int>(FarMesh::kPointsPerBlockSide);
    for (const std::size_t cell : {1U, 2U, 4U, 8U, 16U}) {
        const auto list = FarMesh::ground(cell);
        const auto cells = FarMesh::kCellsPerBlock / cell;
        ASSERT_EQ(list.size(), 6 * cells * cells);
        auto covered = 0;
        for (std::size_t i = 0; i < list.size(); i += 3) {
            const auto x = [&](std::size_t k) { return list[i + k] % kBlockSide; };
            const auto z = [&](std::size_t k) { return list[i + k] / kBlockSide; };
            ASSERT_TRUE(z(0) < kBlockSide && z(1) < kBlockSide && z(2) < kBlockSide);
            covered += std::abs((x(1) - x(0)) * (z(2) - z(0)) - (x(2) - x(0)) * (z(1) - z(0)));
        }
        EXPECT_EQ(covered, 2 * 16 * 16);
    }
}

TEST_F(FarMeshTest, ASkirtHangsAlongTheWholeSide) {
    for (const std::size_t cell : {1U, 2U, 4U, 8U, 16U}) {
        const auto list = FarMesh::skirt(cell);
        ASSERT_EQ(list.size(), 6 * FarMesh::kCellsPerBlock / cell);
        EXPECT_TRUE(std::ranges::all_of(list, [](auto point) { return (point & FarMesh::kAlongSide) != 0; }));
        EXPECT_EQ(std::ranges::count_if(list, hangs) * 2, static_cast<std::ptrdiff_t>(list.size()));
        const auto along = [](auto point) { return point & ~(FarMesh::kAlongSide | FarMesh::kHangs); };
        EXPECT_EQ(along(list.front()), 0);
        EXPECT_EQ(along(list.back()), 16);
    }
}

TEST_F(FarMeshTest, DrawsBlocksInARowAtOnceAndLeavesOutTheRest) {
    const auto runs = [](std::uint64_t blocks) {
        std::vector<std::pair<std::size_t, std::size_t>> found;
        FarMesh::each_run([&](std::size_t block) { return (blocks >> block & 1U) != 0; },
                          [&](std::size_t first, std::size_t count) { found.emplace_back(first, count); });
        return found;
    };
    using Runs = std::vector<std::pair<std::size_t, std::size_t>>;
    EXPECT_EQ(runs(0), Runs{});
    EXPECT_EQ(runs(~std::uint64_t{0}), (Runs{{0, 64}}));
    EXPECT_EQ(runs((std::uint64_t{1} << 63U) | 0b10111U), (Runs{{0, 3}, {4, 1}, {63, 1}}));
}

TEST_F(FarMeshTest, KnowsHowHighEachBlockReaches) {
    const auto reaches = FarMesh::reaches(hill());
    EXPECT_NEAR(reaches[0].lowest, 0.0F, 0.1F);
    EXPECT_NEAR(reaches[0].highest, 64.0F, 0.1F);
    EXPECT_NEAR(reaches[63].lowest, 448.0F, 0.1F);
    EXPECT_NEAR(reaches[63].highest, 512.0F, 0.1F);
}

}  // namespace
}  // namespace vw::client
