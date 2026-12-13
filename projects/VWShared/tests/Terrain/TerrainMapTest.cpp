#include <VWShared/Terrain/TerrainMap.hpp>

#include <VWShared/Terrain/LandSpot.hpp>

#include <gtest/gtest.h>

#include <stdexcept>

namespace vw {
namespace {

constexpr globe::PieceId kPiece{.level = globe::PieceId::kFinest};

/// Rises 1 cm with every column and 3 cm with every row.
std::shared_ptr<const TerrainChunk> slope(const globe::PieceId& id, std::int32_t start = 0) {
    std::vector<std::int32_t> heights;
    for (std::size_t z = 0; z < TerrainChunk::kSamplesPerSide; ++z) {
        for (std::size_t x = 0; x < TerrainChunk::kSamplesPerSide; ++x) {
            heights.push_back(start + static_cast<std::int32_t>(x + 3 * z));
        }
    }
    return std::make_shared<const TerrainChunk>(id, 1, std::move(heights));
}

/// So many cells from the corner of a piece, and 50 m up.
wire::WorldPosition over(const globe::PieceId& piece, double column, double row) {
    return position_of(globe::Place::above(piece.direction_at(globe::PieceId::Spot{column, row}), 50.0));
}

TEST(TerrainMapTest, AnswersAnywhereOnKnownLand) {
    constexpr auto kLast = (1U << globe::PieceId::kFinest) - 1;
    // In the middle of a patch, at its corner, and where the pole is.
    for (const auto& piece : {globe::PieceId{0, globe::PieceId::kFinest, 7'000, 9'000},
                              globe::PieceId{3, globe::PieceId::kFinest, kLast, 0},
                              globe::PieceId::containing({0, 1, 0}, globe::PieceId::kFinest)}) {
        TerrainMap map;
        map.put(slope(piece));
        EXPECT_NEAR(*map.height_at(over(piece, 0.25, 0.5)), 0.0175F, 1e-4F);
        EXPECT_NEAR(*map.height_at(over(piece, 127.75, 127.75)), 5.11F, 1e-4F);

        map.put(slope(piece, 100));
        EXPECT_EQ(map.size(), 1U);
        EXPECT_NEAR(*map.height_at(over(piece, 0.01, 0.01)), 1.0F, 1e-3F);
        for (const auto side : globe::PatchNet::kSides) {
            EXPECT_FALSE(map.height_at(middle_of(piece.beyond(side))));
        }
        map.remove(piece);
        EXPECT_FALSE(map.height_at(over(piece, 0.25, 0.5)));
    }
}

TEST(TerrainMapTest, TheGroundIsTheTwoTrianglesOfEachSquareMetre) {
    std::vector<std::int32_t> heights(TerrainChunk::kSampleCount);
    heights[0] = 100;
    const TerrainChunk chunk{kPiece, 1, heights};
    EXPECT_FLOAT_EQ(chunk.height_at(0, 0), 1.0F);
    EXPECT_FLOAT_EQ(chunk.height_at(0.25F, 0.25F), 0.5F);
    EXPECT_FLOAT_EQ(chunk.height_at(0.5F, 0.5F), 0.0F);
    EXPECT_FLOAT_EQ(chunk.height_at(0.75F, 0.75F), 0.0F);
}

TEST(TerrainMapTest, AChunkRefusesWrongHeights) {
    EXPECT_THROW(TerrainChunk(kPiece, 1, {1, 2, 3}), std::invalid_argument);
    std::vector<std::int32_t> heights(TerrainChunk::kSampleCount);
    heights.back() = TerrainChunk::kMaxHeightCentimetres + 1;
    EXPECT_THROW(TerrainChunk(kPiece, 1, heights), std::invalid_argument);
}

}  // namespace
}  // namespace vw
