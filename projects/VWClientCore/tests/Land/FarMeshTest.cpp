#include <VWClientCore/Land/FarMesh.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>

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

TEST_F(FarMeshTest, EveryBlockCoversItsOwnGroundAndNoMore) {
    for (const std::size_t cell : {1U, 2U, 4U, 8U, 16U}) {
        const auto list = FarMesh::triangles(cell);
        const auto per_block = FarMesh::indices_per_block(cell);
        ASSERT_EQ(list.size(), per_block * FarMesh::kBlocks);
        for (std::size_t block = 0; block < FarMesh::kBlocks; ++block) {
            auto covered = 0;
            for (auto i = block * per_block; i < (block + 1) * per_block; i += 3) {
                const auto x = [&](std::size_t k) {
                    return static_cast<int>((list[i + k] & ~FarMesh::kHangs) % kSide);
                };
                const auto z = [&](std::size_t k) {
                    return static_cast<int>((list[i + k] & ~FarMesh::kHangs) / kSide);
                };
                for (std::size_t k = 0; k < 3; ++k) {
                    const auto left = static_cast<int>(block % 8 * 16);
                    const auto top = static_cast<int>(block / 8 * 16);
                    ASSERT_TRUE(x(k) >= left && x(k) <= left + 16 && z(k) >= top && z(k) <= top + 16);
                }
                if (!hangs(list[i]) && !hangs(list[i + 1]) && !hangs(list[i + 2])) {
                    covered += std::abs((x(1) - x(0)) * (z(2) - z(0)) - (x(2) - x(0)) * (z(1) - z(0)));
                }
            }
            ASSERT_EQ(covered, 2 * 16 * 16);
        }
    }
}

TEST_F(FarMeshTest, DrawsEachBlockOnceAndLeavesOutTheRest) {
    std::array<std::size_t, FarMesh::kBlocks> cells{};
    cells[0] = cells[1] = cells[2] = 2;
    cells[3] = cells[63] = 4;
    std::array<std::size_t, FarMesh::kBlocks> drawn{};
    auto calls = 0;
    FarMesh::each_run([&](std::size_t block) { return cells[block]; },
                      [&](std::size_t cell, std::size_t first, std::size_t count) {
                          std::fill_n(drawn.begin() + static_cast<std::ptrdiff_t>(first), count, cell);
                          ++calls;
                      });
    EXPECT_EQ(drawn, cells);
    EXPECT_EQ(calls, 3);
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
