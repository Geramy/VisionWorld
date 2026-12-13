#include "LandTown.hpp"

namespace vw::server {
namespace {

using namespace land;

using LandNewsTest = LandTown;

constexpr std::chrono::seconds kLater{2};

TEST_F(LandNewsTest, PlayersKnowTheCitiesAroundThem) {
    ASSERT_TRUE(enter(kAnn));
    ASSERT_TRUE(enter(kBob));
    EXPECT_TRUE(heard(kAnn).cities.empty()) << "free ground is no news";
    const auto city = claim(kAnn, kCities.at(1, 1));
    claim(kBob, kCities.at(3, 1));
    step(kLater);
    const auto& plan = *heard(kAnn).cities.at(kCities.at(1, 1));
    EXPECT_EQ(plan.city, city);
    EXPECT_EQ(plan.owner_of(plan.at({.x = 5, .z = 5}))->who, LandOwner{person(kAnn)});
    EXPECT_EQ(plan.owner_of(plan.at({.x = 5, .z = 5}))->name, "Peer");
    EXPECT_EQ(heard(kAnn).city_packets, 1U) << "the other is too far away";

    stand(kAnn, ground_at(2, 0, 8, 8));
    step(kLater);
    EXPECT_EQ(heard(kAnn).city_packets, 2U) << "only what is new";
    EXPECT_TRUE(heard(kAnn).cities.contains(kCities.at(3, 1)));
}

TEST_F(LandNewsTest, ThePolesAreLikeAnyOtherPlace) {
    const CityGrid around_pole{
        CityPlace{.middle = globe::Place::above({0, -1, 0}, 0), .ahead = {1 << 30, 0, 0}}};
    ASSERT_TRUE(enter(kAnn));
    const auto city = claim(kAnn, around_pole.at(0, 0));
    for (const auto& side : {wire::Vec3{900, 0, 0}, wire::Vec3{-900, 0, 0}, wire::Vec3{0, 0, -900}}) {
        const auto pole = position_of(globe::Place::above({0, -1, 0}, 0));
        stand(kAnn, kSpawn);
        step(kLater);
        transport_.heard[kAnn].cities.clear();
        stand(kAnn, moved_by(pole, side));
        step(kLater);
        ASSERT_TRUE(heard(kAnn).cities.contains(around_pole.at(0, 0)));
        EXPECT_EQ(heard(kAnn).cities.at(around_pole.at(0, 0))->city, city);
    }
}

TEST_F(LandNewsTest, PlansShowParcelsRoadsAndNewOwners) {
    ASSERT_TRUE(enter(kAnn));
    ASSERT_TRUE(enter(kBob));
    const auto city = claim(kAnn, kCities.at(1, 0));
    const auto parcel = AreaId{ask(kAnn, SplitArea{city, TileSet::rectangle({0, 0}, 2, 8)}).made()};
    ASSERT_FALSE(ask(kAnn, GiveArea{parcel, person(kBob)}).refusal());
    step(kLater);
    const auto& plan = *heard(kAnn).cities.at(kCities.at(1, 0));
    EXPECT_EQ(plan.at({.x = 1, .z = 7}).id, parcel);
    EXPECT_EQ(plan.owner_of(plan.at({.x = 1, .z = 7}))->who, LandOwner{person(kBob)});
    EXPECT_EQ(plan.at({.x = 2, .z = 7}).id, city);
    EXPECT_EQ(plan, *heard(kBob).cities.at(kCities.at(1, 0)));
}

TEST_F(LandNewsTest, ABusyCityIsNotToldAgainForEachChange) {
    ASSERT_TRUE(enter(kAnn));
    const auto city = claim(kAnn, kCities.at(1, 0));
    step(kLater);
    const auto before = heard(kAnn).city_packets;
    for (std::int32_t i = 0; i < 6; ++i) {
        ASSERT_FALSE(ask(kAnn, SplitArea{city, TileSet::rectangle({i * 2, 0}, 2, 2)}).refusal());
    }
    EXPECT_LE(heard(kAnn).city_packets, before + 1);
    step(kLater);
    EXPECT_EQ(heard(kAnn).cities.at(kCities.at(1, 0))->areas.size(), 7U);
}

TEST_F(LandNewsTest, RightsFollowThePlayerAndTheOwner) {
    ASSERT_TRUE(enter(kAnn));
    ASSERT_TRUE(enter(kBob));
    const auto city = claim(kAnn, kCities.at(1, 0));
    EXPECT_EQ(heard(kBob).rights->area(), std::nullopt);
    stand(kBob, ground_at(1, 0, 8, 8));
    step();
    EXPECT_EQ(heard(kBob).rights->area(), city);
    EXPECT_EQ(heard(kBob).rights->actions(), ActionSet{Action::Enter});
    ASSERT_FALSE(
        ask(kAnn, GiveRight{city, person(kBob), {{Action::Enter, Action::Build}, {}}}).refusal());
    EXPECT_TRUE(heard(kBob).rights->actions().contains(Action::Build));
    stand(kAnn, ground_at(1, 0, 8, 8));
    step();
    EXPECT_EQ(heard(kAnn).rights->actions(), ActionSet::all());
}

TEST_F(LandNewsTest, OwnLandIsToldWhereverThePlayerIs) {
    ASSERT_TRUE(enter(kAnn));
    const auto city = claim(kAnn, kCities.at(-900, 40));
    ASSERT_EQ(heard(kAnn).own_land.size(), 1U);
    EXPECT_EQ(heard(kAnn).own_land.front().area, city);
    EXPECT_EQ(heard(kAnn).own_land.front().place, (kCities.at(-900, 40)));
    EXPECT_TRUE(heard(kAnn).own_land.front().is_whole_city());
    EXPECT_FALSE(heard(kAnn).cities.contains(kCities.at(-900, 40)));
}

}  // namespace
}  // namespace vw::server
