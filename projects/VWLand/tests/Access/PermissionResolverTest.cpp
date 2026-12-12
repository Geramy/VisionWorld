#include "AccessFixture.hpp"

#include <cmath>

namespace vw::land {
namespace {

class PermissionResolverTest : public AccessFixture {
protected:
    static constexpr ActionSet kBuild{Action::Build};
};

TEST_F(PermissionResolverTest, RightsEndOnTheBorder) {
    give(parcel_, kBob, kBuild);
    EXPECT_TRUE(resolver_.explain(request(kBob, Action::Build, 63.99F, 0)));
    EXPECT_EQ(resolver_.explain(request(kBob, Action::Build, 64.0F, 0)), no(Reason::NotGiven, city_));
    EXPECT_FALSE(resolver_.explain(request(kBob, Action::Build, -1.0F, 0))) << "not a position";
}

TEST_F(PermissionResolverTest, AllLandUnderABuildingMustAllowIt) {
    give(parcel_, kBob, kBuild);
    EXPECT_EQ(resolver_.explain(request(kBob, Action::Build, 56, 8), 8, 8),
              yes(Reason::GivenToPerson, parcel_));
    EXPECT_EQ(resolver_.explain(request(kBob, Action::Build, 56, 8), 9, 8),
              no(Reason::NotGiven, city_));
    EXPECT_EQ(resolver_.explain(request(kAnn, Action::Build, 56, 8), 20, 9).reason,
              Reason::Unclaimed)
        << "it reaches out of the city, where nobody may build";
    EXPECT_TRUE(resolver_.explain(request(kAnn, Action::Enter, 56, 8), 200, 200)) << "a giant";
    EXPECT_FALSE(resolver_.explain(request(kAnn, Action::Build, 8, 8), std::nanf(""), 1));
    EXPECT_FALSE(resolver_.explain(request(kAnn, Action::Build, 8, 8), 5'000, 1));
}

TEST_F(PermissionResolverTest, UnclaimedLandIsOnlyForWalking) {
    const Request there{kAnn, Action::Enter, {-7, 3, wire::Vec3{0, 0, 0}}, 0, kNow};
    EXPECT_EQ(resolver_.explain(there), (Answer{true, Reason::Unclaimed, {}}));
    for (const auto action : kAllActions) {
        auto request = there;
        request.action = action;
        EXPECT_EQ(static_cast<bool>(resolver_.explain(request)), action == Action::Enter);
    }
}

TEST_F(PermissionResolverTest, RightsEndOnTime) {
    const auto soon = kNow + std::chrono::seconds{10};
    give(parcel_, kBob, kBuild, {soon});
    auto build = request(kBob, Action::Build);
    EXPECT_TRUE(resolver_.explain(build));
    build.now = soon;
    EXPECT_FALSE(resolver_.explain(build));

    ASSERT_EQ(run(access_rules_.ban(kAnn, parcel_, kBob, {soon}, kNow)), std::nullopt);
    auto enter = request(kBob, Action::Enter);
    EXPECT_FALSE(resolver_.explain(enter));
    enter.now = soon;
    EXPECT_TRUE(resolver_.explain(enter));
}

TEST_F(PermissionResolverTest, ARemovedFriendLosesTheRightsOfFriends) {
    make_friends(kAnn, kBob);
    give(parcel_, OwnersFriends{}, kBuild);
    EXPECT_TRUE(ask(kBob, Action::Build));
    ASSERT_EQ(run(people_rules_.unfriend(kAnn, kBob)), std::nullopt);
    EXPECT_FALSE(ask(kBob, Action::Build));

    ASSERT_EQ(run(people_rules_.befriend(kBob, kAnn)), std::nullopt);
    EXPECT_FALSE(ask(kBob, Action::Build)) << "asking is not enough";
}

TEST_F(PermissionResolverTest, ARemovedMemberLosesTheRightsOfTheGroup) {
    const auto club = found_group(kCat);
    join(kCat, club, kBob);
    const auto builder = add_role(kCat, club, {"Builder", {}, false});
    give(parcel_, GroupMembers{club, builder}, kBuild);
    EXPECT_FALSE(ask(kBob, Action::Build)) << "only builders may";
    ASSERT_EQ(run(group_rules_.assign(kCat, club, kBob, builder)), std::nullopt);
    EXPECT_TRUE(ask(kBob, Action::Build));
    ASSERT_EQ(run(group_rules_.remove(kCat, club, kBob)), std::nullopt);
    EXPECT_FALSE(ask(kBob, Action::Build));

    ASSERT_EQ(run(group_rules_.dissolve(kCat, club)), std::nullopt);
    EXPECT_FALSE(ask(kCat, Action::Build));
}

TEST_F(PermissionResolverTest, RolesDecideOnLandOfTheGroup) {
    const auto club = found_group(kAnn);
    join(kAnn, club, kBob);
    join(kAnn, club, kCat);
    const auto builder = add_role(kAnn, club, {"Builder", {Action::Build}, false});
    ASSERT_EQ(run(group_rules_.assign(kAnn, club, kBob, builder)), std::nullopt);
    ASSERT_EQ(run(rules_.transfer(kAnn, parcel_, club)), std::nullopt);
    EXPECT_EQ(ask(kAnn, Action::Manage), yes(Reason::Owner, parcel_)) << "as its head";
    EXPECT_EQ(ask(kBob, Action::Build), yes(Reason::GroupRole, parcel_));
    EXPECT_FALSE(ask(kBob, Action::Manage));
    EXPECT_FALSE(ask(kCat, Action::Build));
    EXPECT_FALSE(resolver_.explain(request(kBob, Action::Build, 500))) << "the city is Ann's own";
}

TEST_F(PermissionResolverTest, LandOfAVanishedOwnerIsFrozen) {
    give(parcel_, kBob, ActionSet::all());
    give(parcel_, Everyone{}, kBuild);
    ASSERT_EQ(run(people_rules_.remove(kAnn)), std::nullopt);
    for (const auto action : kAllActions) {
        if (action != Action::Enter) {
            EXPECT_EQ(ask(kBob, action), no(Reason::OwnerGone, parcel_));
        }
    }
    EXPECT_TRUE(ask(kBob, Action::Enter));
    EXPECT_FALSE(ask(kCat, Action::Enter)) << "what was private stays private";

    ASSERT_EQ(run(rules_.transfer(kAnn, parcel_, kBob)), std::nullopt);
    ASSERT_EQ(run(rules_.vacate({kAnn})), std::nullopt);
    EXPECT_EQ(resolver_.explain(request(kBob, Action::Build, 500)), no(Reason::OwnerGone, city_));
}

TEST_F(PermissionResolverTest, LandCannotWallOffTravel) {
    give(city_, Everyone{}, {});
    ASSERT_EQ(run(access_rules_.ban(kAnn, city_, kBob, {}, kNow)), std::nullopt);
    auto flight = request(kBob, Action::Enter, 500);
    flight.above_ground_metres = 500.0F;
    EXPECT_FALSE(resolver_.explain(flight));
    flight.above_ground_metres = 500.1F;
    EXPECT_EQ(resolver_.explain(flight), yes(Reason::OpenSky, city_));
    flight.above_ground_metres = std::nanf("");
    EXPECT_FALSE(resolver_.explain(flight));

    ASSERT_EQ(run(rules_.set_road(kAnn, parcel_, true)), std::nullopt);
    EXPECT_EQ(ask(kBob, Action::Enter), yes(Reason::PublicRoad, parcel_));
    EXPECT_FALSE(ask(kBob, Action::Build));
}

TEST_F(PermissionResolverTest, LimitsOfTheCityBindTheOwnerToo) {
    auto build = request(kAnn, Action::Build);
    build.above_ground_metres = 501.0F;
    EXPECT_EQ(resolver_.explain(build), no(Reason::BeyondCityLimits, parcel_));
    auto dig = request(kAnn, Action::Terraform);
    dig.where = {0, 0, wire::Vec3{8, -100, 8}};
    EXPECT_TRUE(resolver_.explain(dig));
    dig.where = {0, 0, wire::Vec3{8, -100.5F, 8}};
    EXPECT_EQ(resolver_.explain(dig), no(Reason::BeyondCityLimits, parcel_));
    dig.person = kBob;
    EXPECT_EQ(resolver_.explain(dig).reason, Reason::NotGiven) << "his real problem";
}

TEST_F(PermissionResolverTest, AStateGivesNoPowerOverTheLandOfItsMembers) {
    ASSERT_EQ(run(rules_.claim({kBob, {1, 0}, "Bob's", {}, {}})), std::nullopt);
    const auto bobs = map_.area_at({1, 0, wire::Vec3{0, 0, 0}})->id;
    regions_.apply(*region_rules_.found(kBob, bobs, "State"));
    const AreaId state{ids_.last()};
    regions_.apply(*region_rules_.invite(kBob, state, {city_}));
    regions_.apply(*region_rules_.accept(kAnn, state, city_));
    EXPECT_FALSE(ask(kBob, Action::Build)) << "not even for its leader";
    give(parcel_, Neighbours{state}, kBuild);
    EXPECT_EQ(ask(kBob, Action::Build), yes(Reason::GivenToNeighbours, parcel_));
    EXPECT_FALSE(ask(kCat, Action::Build));
    regions_.apply(*region_rules_.leave(kBob, bobs));
    EXPECT_FALSE(ask(kBob, Action::Build));
}

TEST_F(PermissionResolverTest, EveryReasonHasWords) {
    for (auto i = 0; i <= static_cast<int>(Reason::BeyondCityLimits); ++i) {
        EXPECT_NE(describe(static_cast<Reason>(i)), "unknown");
    }
}

TEST_F(PermissionResolverTest, GuestsEnterWhereEveryoneMay) {
    const PersonId guest{};
    EXPECT_EQ(ask(guest, Action::Enter), yes(Reason::GivenToEveryone, parcel_)) << "new land";
    give(parcel_, Everyone{}, {});
    EXPECT_EQ(ask(guest, Action::Enter), no(Reason::NotGiven, parcel_));
    give(parcel_, Everyone{}, {Action::Enter, Action::Copy});
    EXPECT_EQ(ask(guest, Action::Enter), yes(Reason::GivenToEveryone, parcel_));
    EXPECT_EQ(ask(guest, Action::Copy).reason, Reason::NoSuchPerson);
}

}  // namespace
}  // namespace vw::land
