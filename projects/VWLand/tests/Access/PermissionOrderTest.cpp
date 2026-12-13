#include "AccessFixture.hpp"

namespace vw::land {
namespace {

/// Each test lets one rule decide against the rules after it.
class PermissionOrderTest : public AccessFixture {
protected:
    static constexpr ActionSet kBuild{Action::Build};
};

TEST_F(PermissionOrderTest, ASuspendedAccountMayDoNothing) {
    ASSERT_EQ(run(people_rules_.suspend(kAnn, Term{})), std::nullopt);
    for (const auto action : kAllActions) {
        EXPECT_FALSE(ask(kAnn, action)) << "not even on her own land";
        EXPECT_EQ(ask(kAnn, action).reason, Reason::Suspended);
    }
    auto flying = request(kAnn, Action::Enter);
    flying.above_ground_metres = 5'000.0F;
    EXPECT_FALSE(resolver_.explain(flying));
    EXPECT_EQ(resolver_.explain_on(area(parcel_), kAnn, Action::Enter, kNow).reason,
              Reason::Suspended);

    ASSERT_EQ(run(people_rules_.suspend(kAnn, Term{kNow})), std::nullopt);
    EXPECT_TRUE(ask(kAnn, Action::Build)) << "it ended";
}

TEST_F(PermissionOrderTest, TheOwnerMayDoEverythingAndIsNeverLockedOut) {
    ASSERT_EQ(run(rules_.transfer(kAnn, parcel_, kBob)), std::nullopt);
    ASSERT_EQ(run(access_rules_.ban(kAnn, city_, kBob, {}, kNow)), std::nullopt);
    for (const auto action : kAllActions) {
        EXPECT_EQ(ask(kBob, action), yes(Reason::Owner, parcel_));
    }
    EXPECT_EQ(resolver_.explain(request(kBob, Action::Enter, 500)), no(Reason::BannedFromCity, city_));
    EXPECT_FALSE(ask(kAnn, Action::Build)) << "holding the city gives no right on a parcel";
}

TEST_F(PermissionOrderTest, ABanBeatsEveryRight) {
    give(parcel_, kBob, ActionSet::all());
    give(parcel_, Everyone{}, {Action::Enter, Action::Build});
    AccessList list = access_.of(parcel_);
    list.bans.emplace(kBob, Term{});
    access_.apply({.put = {list}, .gone = {}});
    EXPECT_EQ(ask(kBob, Action::Build), no(Reason::BannedFromArea, parcel_));
    EXPECT_EQ(ask(kBob, Action::Enter), no(Reason::BannedFromArea, parcel_));

    ASSERT_EQ(run(access_rules_.ban(kAnn, city_, kBob, {}, kNow)), std::nullopt);
    EXPECT_EQ(ask(kBob, Action::Enter), no(Reason::BannedFromCity, parcel_)) << "the city first";
    EXPECT_TRUE(ask(kCat, Action::Build));
}

TEST_F(PermissionOrderTest, APersonComesBeforeTheirGroup) {
    const auto club = found_group(kBob);
    give(parcel_, GroupMembers{club, {}}, {Action::Build, Action::Copy});
    EXPECT_EQ(ask(kBob, Action::Build), yes(Reason::GivenToGroup, parcel_));
    give(parcel_, kBob, kBuild);
    EXPECT_EQ(ask(kBob, Action::Build), yes(Reason::GivenToPerson, parcel_));
    EXPECT_EQ(ask(kBob, Action::Copy), yes(Reason::GivenToGroup, parcel_))
        << "what the first list leaves open, the next may give";
}

TEST_F(PermissionOrderTest, AGroupComesBeforeFriends) {
    make_friends(kAnn, kBob);
    give(parcel_, OwnersFriends{}, kBuild);
    EXPECT_EQ(ask(kBob, Action::Build), yes(Reason::GivenToFriends, parcel_));
    give(parcel_, GroupMembers{found_group(kBob), {}}, kBuild);
    EXPECT_EQ(ask(kBob, Action::Build), yes(Reason::GivenToGroup, parcel_));
}

TEST_F(PermissionOrderTest, FriendsComeBeforeNeighboursAndThoseBeforeEveryone) {
    ASSERT_EQ(run(rules_.claim({kBob, kCities.at(1, 0), "Bob's", {}, {}})), std::nullopt);
    const auto bobs = map_.area_at(kCities.place(1, 0, {1, 0, 1}))->id;
    give(parcel_, Everyone{}, kBuild);
    EXPECT_EQ(ask(kBob, Action::Build), yes(Reason::GivenToEveryone, parcel_));
    give(parcel_, Neighbours{bobs}, kBuild);
    EXPECT_EQ(ask(kBob, Action::Build), yes(Reason::GivenToNeighbours, parcel_));
    make_friends(kAnn, kBob);
    give(parcel_, OwnersFriends{}, kBuild);
    EXPECT_EQ(ask(kBob, Action::Build), yes(Reason::GivenToFriends, parcel_));
    EXPECT_EQ(ask(kCat, Action::Build), yes(Reason::GivenToEveryone, parcel_));
}

TEST_F(PermissionOrderTest, WhatNobodyGaveIsRefused) {
    make_friends(kAnn, kBob);
    EXPECT_EQ(ask(kBob, Action::Enter), yes(Reason::GivenToEveryone, parcel_));
    for (const auto action : kAllActions) {
        if (action != Action::Enter) {
            EXPECT_EQ(ask(kBob, action), no(Reason::NotGiven, parcel_))
                << "friendship alone gives nothing";
        }
    }
    EXPECT_EQ(ask(PersonId{99}, Action::Build).reason, Reason::NoSuchPerson);
    EXPECT_EQ(ask(PersonId{99}, Action::Enter), yes(Reason::GivenToEveryone, parcel_));
}

TEST_F(PermissionOrderTest, NoActionIncludesAnother) {
    for (const auto given : kAllActions) {
        give(parcel_, kBob, {given});
        for (const auto asked : kAllActions) {
            EXPECT_EQ(static_cast<bool>(ask(kBob, asked)), asked == given || asked == Action::Enter)
                << static_cast<int>(given) << " and " << static_cast<int>(asked);
        }
    }
}

}  // namespace
}  // namespace vw::land
