#include <VWBot/Land/LandCheck.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

namespace vw::bot {
namespace {

using globe::PieceId;

std::shared_ptr<const TerrainChunk> flat(const PieceId& id, std::int32_t height,
                                         std::uint32_t version = 1) {
    return std::make_shared<const TerrainChunk>(
        id, version, std::vector<std::int32_t>(TerrainChunk::kSampleCount, height));
}

constexpr PieceId kPiece{.patch = 2, .level = PieceId::kFinest, .column = 40, .row = 90};

/// In a corner of its patch, so that two of its neighbours count their rows another way.
constexpr PieceId kCorner{.patch = 2, .level = PieceId::kFinest, .column = 0, .row = 0};

TEST(LandCheckTest, FindsLandThatDoesNotMeet) {
    for (const auto& piece : {kPiece, kCorner}) {
        TerrainMap land;
        land.put(flat(piece, 5));
        land.put(flat(piece.neighbours()[0], 5));
        land.put(flat(piece.neighbours()[3], 5));
        EXPECT_EQ(LandCheck::count_gaps(land), 0U);
        land.put(flat(piece, 6));
        EXPECT_EQ(LandCheck::count_gaps(land), 2U);
    }
}

TEST(LandCheckTest, ComparesOnlyTheSameVersion) {
    TerrainMap a;
    TerrainMap b;
    a.put(flat(kPiece, 5));
    b.put(flat(kPiece, 6, 2));
    EXPECT_EQ(LandCheck::count_differences(a, b), 0U);
    b.put(flat(kPiece, 6));
    EXPECT_EQ(LandCheck::count_differences(a, b), 1U);
}

TEST(LandCheckTest, NeedsLandOnAllSides) {
    const auto place = position_of(globe::Place::above(kPiece.direction_at(64, 64), 0.0));
    TerrainMap land;
    EXPECT_FALSE(LandCheck::surrounds(land, place));
    land.put(flat(kPiece, 0));
    for (const auto& side : kPiece.neighbours()) {
        EXPECT_FALSE(LandCheck::surrounds(land, place));
        land.put(flat(side, 0));
        for (const auto& corner : side.neighbours()) {
            land.put(flat(corner, 0));
        }
    }
    EXPECT_TRUE(LandCheck::surrounds(land, place));
}

}  // namespace
}  // namespace vw::bot
