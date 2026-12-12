#include "PeopleFixture.hpp"

namespace vw::land {
namespace {

using PeopleRulesTest = PeopleFixture;

TEST_F(PeopleRulesTest, FriendshipTakesTwo) {
    ASSERT_EQ(run(people_rules_.befriend(kAnn, kBob)), std::nullopt);
    EXPECT_FALSE(people_.are_friends(kAnn, kBob));
    EXPECT_EQ(run(people_rules_.befriend(kAnn, kBob)), Refusal::AlreadyMember)
        << "asking twice is not an answer";
    ASSERT_EQ(run(people_rules_.befriend(kBob, kAnn)), std::nullopt);
    EXPECT_TRUE(people_.are_friends(kAnn, kBob));
    EXPECT_TRUE(people_.are_friends(kBob, kAnn));
    EXPECT_EQ(run(people_rules_.befriend(kBob, kAnn)), Refusal::AlreadyMember);

    ASSERT_EQ(run(people_rules_.unfriend(kBob, kAnn)), std::nullopt);
    EXPECT_FALSE(people_.are_friends(kAnn, kBob));
    EXPECT_EQ(run(people_rules_.unfriend(kAnn, kBob)), Refusal::NotMember);
}

TEST_F(PeopleRulesTest, OnlyPeopleWithAccountsHaveFriends) {
    EXPECT_EQ(run(people_rules_.befriend(kAnn, kAnn)), Refusal::NoSuchPerson);
    EXPECT_EQ(run(people_rules_.befriend(kAnn, PersonId{99})), Refusal::NoSuchPerson);
    EXPECT_EQ(run(people_rules_.enrol(kAnn)), Refusal::AlreadyMember);
    EXPECT_EQ(run(people_rules_.remove(PersonId{99})), Refusal::NoSuchPerson);
    EXPECT_EQ(run(people_rules_.suspend(PersonId{99}, Term{})), Refusal::NoSuchPerson);
}

TEST_F(PeopleRulesTest, RemovingSomeoneLeavesNoTrace) {
    make_friends(kAnn, kBob);
    make_friends(kBob, kCat);
    const auto shared = found_group(kAnn);
    join(kAnn, shared, kBob);
    const auto alone = found_group(kAnn);
    const auto invited = found_group(kCat);
    ASSERT_EQ(run(group_rules_.invite(kCat, invited, kAnn)), std::nullopt);

    ASSERT_EQ(run(people_rules_.remove(kAnn)), std::nullopt);
    EXPECT_FALSE(people_.exists(kAnn));
    EXPECT_FALSE(people_.are_friends(kAnn, kBob));
    EXPECT_TRUE(people_.are_friends(kBob, kCat));
    EXPECT_FALSE(people_.exists(alone));
    EXPECT_TRUE(group(invited).invited.empty());
    EXPECT_TRUE(group(shared).is_head(kBob)) << "someone must be able to run it";
}

TEST_F(PeopleRulesTest, TheLongestStandingMemberFollowsTheLastHead) {
    const auto club = found_group(kAnn);
    join(kAnn, club, kDan);
    join(kAnn, club, kBob);
    ASSERT_EQ(run(people_rules_.remove(kAnn)), std::nullopt);
    EXPECT_TRUE(group(club).is_head(kDan));
    EXPECT_FALSE(group(club).is_head(kBob));
}

}  // namespace
}  // namespace vw::land
