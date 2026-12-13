#include "LandFixture.hpp"

namespace vw::land {
namespace {

class LettingGoTest : public LandFixture {
protected:
    /// A parcel that Ann gave to Bob.
    AreaId give_to_bob(AreaId city, const TileSet& piece) {
        const auto parcel = split(kAnn, city, piece);
        EXPECT_EQ(run(rules_.transfer(kAnn, parcel, kBob)), std::nullopt);
        return parcel;
    }
};

TEST_F(LettingGoTest, AParcelFallsBackToTheCity) {
    const auto city = claim(kAnn);
    const auto parcel = give_to_bob(city, TileSet::rectangle({0, 0}, 4, 4));
    EXPECT_EQ(run(rules_.let_go(kAnn, parcel)), Refusal::NotYours);
    EXPECT_EQ(run(rules_.let_go(kAnn, AreaId{99})), Refusal::NoSuchArea);
    ASSERT_EQ(run(rules_.let_go(kBob, parcel)), std::nullopt);
    EXPECT_EQ(map_.areas().size(), 1U);
    EXPECT_TRUE(area(city).is_owned_by(kAnn));
    EXPECT_EQ(area(city).tiles, TileSet::whole_city());
}

TEST_F(LettingGoTest, APieceOfYourOwnCityIsNotLost) {
    const auto parcel = split(kAnn, claim(kAnn), TileSet::rectangle({0, 0}, 4, 4));
    EXPECT_EQ(run(rules_.let_go(kAnn, parcel)), Refusal::AlreadyOwner);
}

TEST_F(LettingGoTest, AWholeCityIsFreeForOthers) {
    const auto city = claim(kAnn);
    ASSERT_EQ(run(rules_.let_go(kAnn, city)), std::nullopt);
    EXPECT_EQ(map_.cities().size(), 0U);
    EXPECT_EQ(map_.areas().size(), 0U);
    EXPECT_EQ(map_.founded_by(kAnn), 0U);
    claim(kBob);
}

TEST_F(LettingGoTest, OthersKeepTheirParcelsInACityThatIsLetGo) {
    const auto city = claim(kAnn);
    const auto parcel = give_to_bob(city, TileSet::rectangle({0, 0}, 4, 4));
    ASSERT_EQ(run(rules_.let_go(kAnn, city)), std::nullopt);
    EXPECT_FALSE(area(city).owner);
    EXPECT_TRUE(area(parcel).is_owned_by(kBob));
    EXPECT_EQ(map_.founded_by(kAnn), 1U) << "or anyone could have city after city";

    ASSERT_EQ(run(rules_.claim({kCat, kCities.at(0, 0), "Cat's", {}, {}})), std::nullopt);
    EXPECT_TRUE(area(city).is_owned_by(kCat));
    EXPECT_TRUE(area(parcel).is_owned_by(kBob));
}

TEST_F(LettingGoTest, TheLastOneToLeaveTakesTheCityAlong) {
    const auto city = claim(kAnn);
    const auto parcel = give_to_bob(city, TileSet::rectangle({0, 0}, 4, 4));
    ASSERT_EQ(run(rules_.let_go(kAnn, city)), std::nullopt);
    ASSERT_EQ(run(rules_.let_go(kBob, parcel)), std::nullopt);
    EXPECT_EQ(map_.cities().size(), 0U);
    EXPECT_EQ(map_.areas().size(), 0U);
}

TEST_F(LettingGoTest, NobodyIsLockedInByIt) {
    const auto city = claim(kAnn);
    const auto road = split(kAnn, city, TileSet::rectangle({30, 0}, 2, 30));
    ASSERT_EQ(run(rules_.set_road(kAnn, road, true)), std::nullopt);
    const auto middle = give_to_bob(city, TileSet::rectangle({30, 30}, 2, 2));
    ASSERT_EQ(run(rules_.transfer(kAnn, road, kCat)), std::nullopt);
    EXPECT_EQ(run(rules_.let_go(kCat, road)), Refusal::NoPublicAccess) << "Bob needs it";
    ASSERT_EQ(run(rules_.let_go(kBob, middle)), std::nullopt);
    ASSERT_EQ(run(rules_.let_go(kCat, road)), std::nullopt) << "now nobody does";
    EXPECT_FALSE(area(city).is_road);

    const auto inner = split(kAnn, city, TileSet::rectangle({10, 10}, 4, 4));
    EXPECT_EQ(run(rules_.let_go(kAnn, city)), Refusal::NoPublicAccess)
        << "Ann could not get to " << static_cast<std::uint64_t>(inner);
}

TEST_F(LettingGoTest, OnlyTheCityHasANameToChange) {
    const auto city = claim(kAnn);
    const auto parcel = split(kAnn, city, TileSet::rectangle({0, 0}, 4, 4));
    EXPECT_EQ(run(rules_.rename(kBob, city, "Bob's")), Refusal::NotYours);
    EXPECT_EQ(run(rules_.rename(kAnn, parcel, "Corner")), Refusal::WrongKind);
    EXPECT_EQ(run(rules_.rename(kAnn, city, "")), Refusal::BadName);
    ASSERT_EQ(run(rules_.rename(kAnn, city, "New")), std::nullopt);
    EXPECT_EQ(map_.cities().find(city)->name, "New");
    EXPECT_EQ(map_.founded_by(kAnn), 1U);
}

}  // namespace
}  // namespace vw::land
