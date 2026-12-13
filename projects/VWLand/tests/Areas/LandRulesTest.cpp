#include "LandFixture.hpp"

#include <chrono>
#include <cmath>
#include <string>

namespace vw::land {
namespace {

using LandRulesTest = LandFixture;

TEST_F(LandRulesTest, TheFirstClaimWinsAndTheSecondChangesNothing) {
    const auto first = rules_.claim({kAnn, kCities.at(4, 4), "Ann's", {}, {}});
    const auto second = rules_.claim({kBob, kCities.at(4, 4), "Bob's", {}, {}});
    EXPECT_EQ(run(first), std::nullopt);
    ASSERT_TRUE(second) << "nobody had the land when Bob asked";

    EXPECT_EQ(run(rules_.claim({kBob, kCities.at(4, 4), "Bob's", {}, {}})), Refusal::Taken);
    EXPECT_TRUE(map_.area_at(kCities.place(4, 4, {1, 0, 1}))->is_owned_by(kAnn));
    EXPECT_EQ(map_.cities().size(), 1U);
    EXPECT_EQ(run(rules_.claim({kBob, kCities.at(4, 5), "Bob's", {}, {}})), std::nullopt)
        << "next door is free";
}

TEST_F(LandRulesTest, NobodyClaimsTheGroundOfAnotherCity) {
    claim(kAnn);
    const auto across = CityPlace::facing_north(kCities.place(0, 0, {900, 0, 1'500}));
    EXPECT_EQ(run(rules_.claim({kBob, across, "Bob's", {}, {}})), Refusal::NoRoomForCity);
    const auto behind = CityPlace::facing_north(kCities.place(0, 0, {900, 0, 1'540}));
    EXPECT_EQ(run(rules_.claim({kBob, behind, "Bob's", {}, {}})), std::nullopt);
}

TEST_F(LandRulesTest, OnlyOneCityIsFree) {
    const auto city = claim(kAnn);
    EXPECT_EQ(run(rules_.claim({kAnn, kCities.at(9, 9), "Second", {}, {}})), Refusal::HasFreeCity);
    EXPECT_EQ(run(rules_.transfer(kAnn, city, kBob)), std::nullopt);
    EXPECT_EQ(run(rules_.claim({kAnn, kCities.at(9, 9), "Second", {}, {}})), Refusal::HasFreeCity)
        << "giving the first away does not earn another";
    EXPECT_EQ(run(rules_.claim({kBob, kCities.at(9, 9), "Own", {}, {}})), std::nullopt);
}

TEST_F(LandRulesTest, AHeadsetHasOneFreeCityWhoeverWearsIt) {
    const DeviceKey headset{1};
    ASSERT_EQ(run(rules_.claim({kAnn, kCities.at(0, 0), "Ann's", headset, {}})), std::nullopt);
    EXPECT_EQ(run(rules_.claim({kBob, kCities.at(1, 0), "Bob's", headset, {}})), Refusal::HasFreeCity);
    EXPECT_EQ(run(rules_.claim({kBob, kCities.at(1, 0), "Bob's", headset, {}}, {.per_device = 2})),
              std::nullopt);
    EXPECT_EQ(run(rules_.claim({kCat, kCities.at(2, 0), "Cat's", DeviceKey{2}, {}})), std::nullopt);
    EXPECT_EQ(map_.founded_on(headset), 2U);
}

TEST_F(LandRulesTest, FewCitiesAreClaimedInOneHour) {
    const auto at = [](int minutes) { return Time{std::chrono::minutes{minutes}}; };
    const FreeCities limits{.per_person = 0, .per_device = 0, .per_hour = 2};
    ASSERT_EQ(run(rules_.claim({kAnn, kCities.at(0, 0), "One", {}, at(100)}, limits)), std::nullopt);
    ASSERT_EQ(run(rules_.claim({kAnn, kCities.at(1, 0), "Two", {}, at(130)}, limits)), std::nullopt);
    EXPECT_EQ(run(rules_.claim({kBob, kCities.at(2, 0), "Three", {}, at(159)}, limits)),
              Refusal::NoFreeCitiesNow);
    EXPECT_EQ(run(rules_.claim({kBob, kCities.at(2, 0), "Three", {}, at(160)}, limits)), std::nullopt);
    EXPECT_EQ(run(rules_.claim({kBob, kCities.at(3, 0), "Four", {}, at(189)}, limits)),
              Refusal::NoFreeCitiesNow);
}

TEST_F(LandRulesTest, CitiesNeedAName) {
    EXPECT_EQ(run(rules_.claim({kAnn, kCities.at(0, 0), "", {}, {}})), Refusal::BadName);
    EXPECT_EQ(run(rules_.claim({kAnn, kCities.at(0, 0), std::string(65, 'a'), {}, {}})), Refusal::BadName);
}

TEST_F(LandRulesTest, GivesLandToPeopleAndGroups) {
    const auto city = claim(kAnn);
    const auto parcel = split(kAnn, city, TileSet::rectangle({0, 0}, 4, 4));
    EXPECT_EQ(run(rules_.transfer(kBob, parcel, kBob)), Refusal::NotYours);
    EXPECT_EQ(run(rules_.transfer(kAnn, parcel, kAnn)), Refusal::AlreadyOwner);
    EXPECT_EQ(run(rules_.transfer(kAnn, AreaId{999}, kBob)), Refusal::NoSuchArea);

    EXPECT_EQ(run(rules_.transfer(kAnn, parcel, GroupId{7})), std::nullopt);
    EXPECT_TRUE(area(parcel).is_owned_by(GroupId{7}));
    EXPECT_FALSE(area(parcel).is_owned_by(PersonId{7})) << "a group is not a person";
    EXPECT_TRUE(area(city).is_owned_by(kAnn));
}

TEST_F(LandRulesTest, ParcelsKeepTheirOwnerWhenTheCityIsGivenAway) {
    const auto city = claim(kAnn);
    const auto parcel = split(kAnn, city, TileSet::rectangle({0, 0}, 4, 4));
    ASSERT_EQ(run(rules_.transfer(kAnn, parcel, kBob)), std::nullopt);
    ASSERT_EQ(run(rules_.transfer(kAnn, city, kCat)), std::nullopt);
    EXPECT_TRUE(area(parcel).is_owned_by(kBob));
    EXPECT_TRUE(area(city).is_owned_by(kCat));
}

TEST_F(LandRulesTest, MarksLandForSaleUntilItChanges) {
    const auto city = claim(kAnn);
    EXPECT_EQ(run(rules_.offer(kBob, city, Offer{.credits = 5, .buyer = {}})), Refusal::NotYours);
    for (const auto credits : {std::int64_t{0}, std::int64_t{-1}, Offer::kMaxCredits + 1}) {
        EXPECT_EQ(run(rules_.offer(kAnn, city, Offer{.credits = credits, .buyer = {}})),
                  Refusal::BadPrice);
    }
    EXPECT_EQ(run(rules_.offer(kAnn, city, Offer{.credits = 5, .buyer = kAnn})),
              Refusal::AlreadyOwner);

    const Offer offer{.credits = 5, .buyer = kBob};
    EXPECT_EQ(run(rules_.offer(kAnn, city, offer)), std::nullopt);
    EXPECT_EQ(area(city).offer, offer);
    EXPECT_TRUE(area(city).is_owned_by(kAnn)) << "marking sells nothing";
    EXPECT_EQ(run(rules_.offer(kAnn, city, std::nullopt)), std::nullopt);
    EXPECT_EQ(area(city).offer, std::nullopt);

    ASSERT_EQ(run(rules_.offer(kAnn, city, offer)), std::nullopt);
    const auto parcel = split(kAnn, city, TileSet::rectangle({0, 0}, 4, 4));
    EXPECT_EQ(area(city).offer, std::nullopt) << "it is no longer the land that was offered";
    EXPECT_EQ(area(parcel).offer, std::nullopt);

    ASSERT_EQ(run(rules_.offer(kAnn, parcel, offer)), std::nullopt);
    ASSERT_EQ(run(rules_.transfer(kAnn, parcel, kCat)), std::nullopt);
    EXPECT_EQ(area(parcel).offer, std::nullopt) << "the new owner offered nothing";
}

TEST_F(LandRulesTest, LimitsBelongToTheCity) {
    const auto city = claim(kAnn);
    const auto parcel = split(kAnn, city, TileSet::rectangle({0, 0}, 4, 4));
    CityLimits limits;
    limits.highest_build_metres = 50.0F;
    EXPECT_EQ(run(rules_.set_limits(kAnn, parcel, limits)), Refusal::WrongKind);
    EXPECT_EQ(run(rules_.set_limits(kBob, city, limits)), Refusal::NotYours);
    EXPECT_EQ(run(rules_.set_limits(kAnn, city, limits)), std::nullopt);
    EXPECT_EQ(map_.cities().find(city)->limits, limits);
    EXPECT_EQ(map_.founded_by(kAnn), 1U);

    limits.lowest_ground_metres = limits.highest_ground_metres;
    EXPECT_EQ(run(rules_.set_limits(kAnn, city, limits)), Refusal::BadLimits);
    limits.lowest_ground_metres = std::nanf("");
    EXPECT_EQ(run(rules_.set_limits(kAnn, city, limits)), Refusal::BadLimits);
}

TEST_F(LandRulesTest, LandOfAVanishedOwnerStaysUntilSomeoneClaimsTheCity) {
    const auto city = claim(kAnn);
    const auto of_ann = split(kAnn, city, TileSet::rectangle({0, 0}, 4, 4));
    const auto of_bob = split(kAnn, city, TileSet::rectangle({8, 0}, 4, 4));
    ASSERT_EQ(run(rules_.transfer(kAnn, of_bob, kBob)), std::nullopt);
    ASSERT_EQ(run(rules_.offer(kAnn, of_ann, Offer{.credits = 5, .buyer = {}})), std::nullopt);

    ASSERT_EQ(run(rules_.vacate({kAnn})), std::nullopt);
    EXPECT_EQ(area(city).owner, std::nullopt);
    EXPECT_EQ(area(of_ann).owner, std::nullopt);
    EXPECT_EQ(area(of_ann).offer, std::nullopt);
    EXPECT_TRUE(area(of_bob).is_owned_by(kBob));
    EXPECT_EQ(run(rules_.transfer(kAnn, of_ann, kBob)), Refusal::NotYours);

    ASSERT_EQ(run(rules_.claim({kCat, kCities.at(0, 0), "Again", {}, {}})), std::nullopt);
    EXPECT_TRUE(area(city).is_owned_by(kCat));
    EXPECT_TRUE(area(of_ann).is_owned_by(kCat));
    EXPECT_TRUE(area(of_bob).is_owned_by(kBob));
    EXPECT_EQ(map_.cities().find(city)->name, "Again");
}

TEST_F(LandRulesTest, ACityWithoutAnyOwnerIsGone) {
    const auto city = claim(kAnn);
    const auto parcel = split(kAnn, city, TileSet::rectangle({0, 0}, 4, 4));
    ASSERT_EQ(run(rules_.transfer(kAnn, parcel, kBob)), std::nullopt);
    ASSERT_EQ(run(rules_.vacate({kAnn})), std::nullopt);
    ASSERT_EQ(run(rules_.vacate({kBob})), std::nullopt);
    EXPECT_EQ(at(8, 8), std::nullopt);
    EXPECT_EQ(map_.areas().size(), 0U);
    EXPECT_EQ(map_.ground_at(kCities.at(0, 0)), nullptr);
    EXPECT_NE(claim(kBob), city) << "ids are never used again";
}

}  // namespace
}  // namespace vw::land
