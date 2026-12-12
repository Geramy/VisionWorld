#include "LandFixture.hpp"

namespace vw::land {
namespace {

using PublicRoadTest = LandFixture;

constexpr Offer kOffer{.credits = 10, .buyer = {}};

TEST_F(PublicRoadTest, LandInTheMiddleNeedsARoadToBeSold) {
    const auto city = claim(kAnn);
    const auto middle = split(kAnn, city, TileSet::rectangle({30, 30}, 2, 2));
    EXPECT_EQ(run(rules_.transfer(kAnn, middle, kBob)), Refusal::NoPublicAccess);
    EXPECT_EQ(run(rules_.offer(kAnn, middle, kOffer)), Refusal::NoPublicAccess);

    const auto road = split(kAnn, city, TileSet::rectangle({32, 0}, 2, 31));
    ASSERT_EQ(run(rules_.set_road(kAnn, road, true)), std::nullopt);
    EXPECT_EQ(run(rules_.offer(kAnn, middle, kOffer)), std::nullopt);
    EXPECT_EQ(run(rules_.transfer(kAnn, middle, kBob)), std::nullopt);

    EXPECT_EQ(run(rules_.set_road(kAnn, road, false)), Refusal::NoPublicAccess) << "Bob needs it";
    EXPECT_EQ(run(rules_.transfer(kAnn, road, kCat)), std::nullopt) << "it stays a road";
    EXPECT_TRUE(area(road).is_road);
}

TEST_F(PublicRoadTest, ARoadThatLeadsNowhereHelpsNobody) {
    const auto city = claim(kAnn);
    const auto middle = split(kAnn, city, TileSet::rectangle({30, 30}, 2, 2));
    const auto road = split(kAnn, city, TileSet::rectangle({32, 20}, 2, 20));
    ASSERT_EQ(run(rules_.set_road(kAnn, road, true)), std::nullopt);
    EXPECT_EQ(run(rules_.transfer(kAnn, middle, kBob)), Refusal::NoPublicAccess);
    EXPECT_EQ(run(rules_.set_road(kAnn, road, false)), std::nullopt) << "nobody needs it";
}

TEST_F(PublicRoadTest, NeighbouringLandOfTheSameOwnerIsAWayIn) {
    const auto city = claim(kAnn);
    const auto edge = split(kAnn, city, TileSet::rectangle({0, 0}, 2, 2));
    const auto inner = split(kAnn, city, TileSet::rectangle({2, 2}, 2, 2));
    const auto between = split(kAnn, city, TileSet::rectangle({2, 0}, 2, 2));
    EXPECT_EQ(run(rules_.transfer(kAnn, inner, kBob)), Refusal::NoPublicAccess);
    ASSERT_EQ(run(rules_.transfer(kAnn, between, kBob)), std::nullopt);
    EXPECT_EQ(run(rules_.transfer(kAnn, inner, kBob)), std::nullopt) << "through Bob's own land";
    EXPECT_EQ(run(rules_.transfer(kBob, between, kCat)), Refusal::NoPublicAccess)
        << "Bob would be locked in";
    EXPECT_EQ(run(rules_.transfer(kAnn, edge, kCat)), std::nullopt);
}

TEST_F(PublicRoadTest, NobodyCanBeWalledIn) {
    const auto city = claim(kAnn);
    const auto inner = split(kAnn, city, TileSet::rectangle({4, 4}, 4, 4));
    const auto ring = split(kAnn, city, TileSet::rectangle({2, 2}, 8, 8) - area(inner).tiles);
    EXPECT_EQ(run(rules_.transfer(kAnn, ring, kBob)), Refusal::NoPublicAccess);
    EXPECT_EQ(run(rules_.merge(kAnn, inner, ring)), std::nullopt);
}

TEST_F(PublicRoadTest, RoadsMergeOnlyWithRoads) {
    const auto city = claim(kAnn);
    const auto road = split(kAnn, city, TileSet::rectangle({0, 0}, 8, 2));
    ASSERT_EQ(run(rules_.set_road(kAnn, road, true)), std::nullopt);
    EXPECT_EQ(run(rules_.merge(kAnn, road, city)), Refusal::DifferentUse);
    const auto half = split(kAnn, road, TileSet::rectangle({0, 0}, 4, 2));
    EXPECT_TRUE(area(half).is_road);
    EXPECT_EQ(run(rules_.merge(kAnn, road, half)), std::nullopt);
}

}  // namespace
}  // namespace vw::land
