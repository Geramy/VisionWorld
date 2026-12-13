#include "LandFixture.hpp"

#include <random>
#include <vector>

namespace vw::land {
namespace {

using LandSplittingTest = LandFixture;

TEST_F(LandSplittingTest, CutsAParcelOutOfACity) {
    const auto city = claim(kAnn);
    const auto parcel = split(kAnn, city, TileSet::rectangle({2, 2}, 2, 2));
    EXPECT_NE(parcel, city);
    EXPECT_FALSE(area(parcel).is_city());
    EXPECT_TRUE(area(parcel).is_owned_by(kAnn));
    EXPECT_EQ(area(parcel).tiles.size(), 4U) << "32 m by 32 m, the least there is";
    EXPECT_EQ(area(city).tiles.size(), Tile::kPerCity - 4);
}

TEST_F(LandSplittingTest, RefusesPiecesBelowTheLeast) {
    const auto city = claim(kAnn);
    EXPECT_EQ(run(rules_.split(kAnn, city, TileSet::rectangle({2, 2}, 1, 1))), Refusal::TooNarrow);
    EXPECT_EQ(run(rules_.split(kAnn, city, TileSet::rectangle({2, 2}, 1, 60))), Refusal::TooNarrow);
    EXPECT_EQ(run(rules_.split(kAnn, city, TileSet::rectangle({1, 0}, 2, 2))), Refusal::TooNarrow)
        << "what remains has a strip of 16 m";

    const auto parcel = split(kAnn, city, TileSet::rectangle({0, 0}, 3, 2));
    EXPECT_EQ(run(rules_.split(kAnn, parcel, TileSet::rectangle({0, 0}, 2, 2))), Refusal::TooNarrow);
    const auto least = split(kAnn, city, TileSet::rectangle({10, 10}, 2, 2));
    EXPECT_EQ(run(rules_.split(kAnn, least, TileSet::rectangle({10, 10}, 1, 2))),
              Refusal::TooNarrow);
}

TEST_F(LandSplittingTest, RefusesPiecesThatAreNotThere) {
    const auto city = claim(kAnn);
    const auto parcel = split(kAnn, city, TileSet::rectangle({0, 0}, 4, 4));
    EXPECT_EQ(run(rules_.split(kAnn, parcel, {})), Refusal::BadPiece);
    EXPECT_EQ(run(rules_.split(kAnn, parcel, TileSet::rectangle({0, 0}, 4, 4))), Refusal::BadPiece);
    EXPECT_EQ(run(rules_.split(kAnn, parcel, TileSet::rectangle({2, 2}, 4, 4))), Refusal::BadPiece);
    EXPECT_EQ(run(rules_.split(kAnn, city, TileSet::rectangle({0, 0}, 4, 4))), Refusal::BadPiece)
        << "it was cut out a moment before";
    EXPECT_EQ(run(rules_.split(kBob, parcel, TileSet::rectangle({0, 0}, 2, 4))), Refusal::NotYours);
}

TEST_F(LandSplittingTest, ParcelsHangTogetherAndCitiesNeedNot) {
    const auto city = claim(kAnn);
    const auto apart = TileSet::rectangle({0, 0}, 2, 2) | TileSet::rectangle({8, 0}, 2, 2);
    EXPECT_EQ(run(rules_.split(kAnn, city, apart)), Refusal::InPieces);

    const auto strip = split(kAnn, city, TileSet::rectangle({0, 30}, 64, 4));
    EXPECT_FALSE(area(city).tiles.hangs_together());
    EXPECT_EQ(run(rules_.split(kAnn, strip, TileSet::rectangle({30, 30}, 2, 4))), Refusal::InPieces);
}

TEST_F(LandSplittingTest, MergesNeighboursOfOneOwner) {
    const auto city = claim(kAnn);
    const auto west = split(kAnn, city, TileSet::rectangle({0, 0}, 2, 2));
    const auto east = split(kAnn, city, TileSet::rectangle({2, 0}, 2, 2));
    const auto corner = split(kAnn, city, TileSet::rectangle({4, 2}, 2, 2));
    const auto of_bob = split(kAnn, city, TileSet::rectangle({0, 2}, 2, 2));
    ASSERT_EQ(run(rules_.transfer(kAnn, of_bob, kBob)), std::nullopt);

    EXPECT_EQ(run(rules_.merge(kAnn, east, corner)), Refusal::NotTouching) << "only at a corner";
    EXPECT_EQ(run(rules_.merge(kAnn, west, of_bob)), Refusal::DifferentOwners);
    EXPECT_EQ(run(rules_.merge(kBob, west, of_bob)), Refusal::NotYours);
    EXPECT_EQ(run(rules_.merge(kAnn, west, west)), Refusal::NoSuchArea);

    ASSERT_EQ(run(rules_.merge(kAnn, west, east)), std::nullopt);
    EXPECT_EQ(area(west).tiles, TileSet::rectangle({0, 0}, 4, 2));
    EXPECT_FALSE(map_.areas().contains(east));
    EXPECT_EQ(at(40, 8), west);

    ASSERT_EQ(run(rules_.merge(kAnn, corner, city)), std::nullopt);
    EXPECT_FALSE(map_.areas().contains(corner)) << "the city remains, whichever was named first";
}

TEST_F(LandSplittingTest, ParcelsStayInsideOneCity) {
    const auto west = claim(kAnn, kCities.at(0, 0));
    const auto east = claim(kBob, kCities.at(1, 0));
    ASSERT_EQ(run(rules_.transfer(kBob, east, kAnn)), std::nullopt);
    EXPECT_EQ(run(rules_.merge(kAnn, west, east)), Refusal::DifferentCities);
}

TEST_F(LandSplittingTest, ManyRandomCutsNeverLoseLand) {
    std::mt19937 random{7};
    // The library's distributions, and the order of arguments, differ between
    // compilers. The engine itself does not.
    const auto below = [&](std::size_t end) { return random() % end; };
    const auto even = [&](std::size_t pairs) { return static_cast<std::int32_t>(below(pairs) * 2); };
    claim(kAnn);
    int done = 0;
    for (int i = 0; i < 400; ++i) {
        const auto& areas = map_.ground_at(kCities.at(0, 0))->areas();
        const auto& one = *areas[below(areas.size())];
        const auto& other = *areas[below(areas.size())];
        const Tile corner{.x = even(32), .z = even(32)};
        const auto width = even(8) + 2;
        const auto depth = even(8) + 2;
        const auto piece = TileSet::rectangle(corner, width, depth);
        const auto refused = below(4) == 0
                                 ? run(rules_.merge(kAnn, one.id, other.id))
                                 : run(rules_.split(kAnn, one.id, piece & one.tiles));
        done += refused ? 0 : 1;
    }
    RecordProperty("cuts_and_merges", done);
    EXPECT_GT(done, 50);
}

}  // namespace
}  // namespace vw::land
