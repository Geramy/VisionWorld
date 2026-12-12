#include "PeopleFixture.hpp"

namespace vw::land {
namespace {

class FriendRulesTest : public PeopleFixture {
protected:
    std::optional<Refusal> block(PersonId by, PersonId other, const std::string& name = "Name") {
        return run(friend_rules_.block(by, other, name));
    }
};

TEST_F(FriendRulesTest, FriendshipTakesTwo) {
    ASSERT_EQ(run(friend_rules_.befriend(kAnn, kBob)), std::nullopt);
    EXPECT_FALSE(people_.are_friends(kAnn, kBob));
    EXPECT_EQ(run(friend_rules_.befriend(kAnn, kBob)), Refusal::AlreadyMember)
        << "asking twice is not an answer";
    ASSERT_EQ(run(friend_rules_.befriend(kBob, kAnn)), std::nullopt);
    EXPECT_TRUE(people_.are_friends(kAnn, kBob));
    EXPECT_TRUE(people_.are_friends(kBob, kAnn));
    EXPECT_EQ(run(friend_rules_.befriend(kBob, kAnn)), Refusal::AlreadyMember);

    ASSERT_EQ(run(friend_rules_.unfriend(kBob, kAnn)), std::nullopt);
    EXPECT_FALSE(people_.are_friends(kAnn, kBob));
    EXPECT_EQ(run(friend_rules_.unfriend(kAnn, kBob)), Refusal::NotMember);
}

TEST_F(FriendRulesTest, OnlyPeopleWithAccountsHaveFriends) {
    EXPECT_EQ(run(friend_rules_.befriend(kAnn, kAnn)), Refusal::NoSuchPerson);
    EXPECT_EQ(run(friend_rules_.befriend(kAnn, PersonId{99})), Refusal::NoSuchPerson);
    EXPECT_EQ(block(kAnn, kAnn), Refusal::NoSuchPerson);
    EXPECT_EQ(block(kAnn, PersonId{99}), Refusal::NoSuchPerson);
    EXPECT_EQ(run(friend_rules_.unblock(kAnn, kBob)), Refusal::NotMember);
}

TEST_F(FriendRulesTest, FriendsSeeNothingUntilTheyAreLet) {
    ASSERT_EQ(run(friend_rules_.open_to_all(kAnn, Openness::City)), std::nullopt);
    EXPECT_EQ(people_.openness_of(kAnn, kBob), Openness::Nothing) << "they are no friends";
    EXPECT_EQ(run(friend_rules_.open_to(kAnn, kBob, Openness::Visits)), Refusal::NotMember);
    make_friends(kAnn, kBob);
    make_friends(kCat, kAnn);
    EXPECT_EQ(people_.openness_of(kBob, kAnn), Openness::Nothing) << "nobody asked Bob";
    EXPECT_EQ(people_.openness_of(kAnn, kBob), Openness::City);

    ASSERT_EQ(run(friend_rules_.open_to(kAnn, kBob, Openness::Visits)), std::nullopt);
    EXPECT_EQ(people_.openness_of(kAnn, kBob), Openness::Visits);
    EXPECT_EQ(people_.openness_of(kAnn, kCat), Openness::City);
    EXPECT_EQ(people_.openness_of(kBob, kAnn), Openness::Nothing);
    ASSERT_EQ(run(friend_rules_.open_to_all(kAnn, Openness::Nothing)), std::nullopt);
    EXPECT_EQ(people_.openness_of(kAnn, kBob), Openness::Visits);
    EXPECT_EQ(people_.openness_of(kAnn, kCat), Openness::Nothing);
    ASSERT_EQ(run(friend_rules_.open_to(kAnn, kBob, std::nullopt)), std::nullopt);
    EXPECT_EQ(people_.openness_of(kAnn, kBob), Openness::Nothing);
}

TEST_F(FriendRulesTest, ANewFriendshipStartsWithoutOldSettings) {
    make_friends(kAnn, kBob);
    ASSERT_EQ(run(friend_rules_.open_to(kAnn, kBob, Openness::Visits)), std::nullopt);
    ASSERT_EQ(run(friend_rules_.unfriend(kBob, kAnn)), std::nullopt);
    make_friends(kBob, kAnn);
    EXPECT_EQ(people_.openness_of(kAnn, kBob), Openness::Nothing);
}

TEST_F(FriendRulesTest, ABlockEndsWhatTheyHad) {
    make_friends(kAnn, kBob);
    ASSERT_EQ(block(kAnn, kBob), std::nullopt);
    EXPECT_FALSE(people_.are_friends(kAnn, kBob));
    EXPECT_TRUE(people_.has_blocked(kAnn, kBob));
    EXPECT_FALSE(people_.has_blocked(kBob, kAnn));
    EXPECT_EQ(block(kAnn, kBob), Refusal::AlreadyMember);
    EXPECT_EQ(run(friend_rules_.befriend(kAnn, kBob)), Refusal::YouBlocked);

    ASSERT_EQ(run(friend_rules_.befriend(kAnn, kCat)), std::nullopt);
    ASSERT_EQ(block(kAnn, kCat), std::nullopt);
    EXPECT_FALSE(people_.friendships().contains(FriendPair::of(kAnn, kCat)))
        << "Cat must not be able to agree";
    ASSERT_EQ(run(friend_rules_.unblock(kAnn, kBob)), std::nullopt);
    EXPECT_FALSE(people_.are_friends(kAnn, kBob)) << "that takes both again";
    make_friends(kAnn, kBob);
}

/// Bob does the same with Ann, who blocked him, and with Cat, who only does not answer.
TEST_F(FriendRulesTest, TheBlockedPersonGetsTheAnswersOfSomeoneWhoIsIgnored) {
    ASSERT_EQ(block(kAnn, kBob), std::nullopt);
    for (const auto other : {kAnn, kCat}) {
        EXPECT_EQ(run(friend_rules_.befriend(kBob, other)), std::nullopt);
        EXPECT_EQ(run(friend_rules_.befriend(kBob, other)), Refusal::AlreadyMember);
        EXPECT_EQ(run(friend_rules_.open_to(kBob, other, Openness::City)), Refusal::NotMember);
        EXPECT_EQ(run(friend_rules_.unfriend(kBob, other)), std::nullopt);
        EXPECT_EQ(run(friend_rules_.unfriend(kBob, other)), Refusal::NotMember);
        EXPECT_EQ(run(friend_rules_.befriend(kBob, other)), std::nullopt);
        EXPECT_EQ(block(kBob, other), std::nullopt);
        EXPECT_EQ(run(friend_rules_.befriend(kBob, other)), Refusal::YouBlocked);
        EXPECT_EQ(run(friend_rules_.unblock(kBob, other)), std::nullopt);
    }
}

TEST_F(FriendRulesTest, ARequestThatWaitedStaysWhenItsSenderIsBlocked) {
    ASSERT_EQ(run(friend_rules_.befriend(kBob, kAnn)), std::nullopt);
    ASSERT_EQ(block(kAnn, kBob), std::nullopt);
    EXPECT_TRUE(people_.friendships().contains(FriendPair::of(kAnn, kBob)));
    EXPECT_EQ(run(friend_rules_.befriend(kAnn, kBob)), Refusal::YouBlocked);
}

TEST_F(FriendRulesTest, ABadNameIsNotKept) {
    ASSERT_EQ(block(kAnn, kBob, "Bob"), std::nullopt);
    ASSERT_EQ(block(kAnn, kCat, "C\nat"), std::nullopt);
    EXPECT_EQ(people_.blocks().find({kAnn, kBob})->name, "Bob");
    EXPECT_EQ(people_.blocks().find({kAnn, kCat})->name, "");
}

TEST_F(FriendRulesTest, ListsHaveAnEnd) {
    for (std::uint64_t i = 0; i < 300; ++i) {
        ASSERT_EQ(run(people_rules_.enrol(PersonId{1'000 + i})), std::nullopt);
    }
    for (std::uint64_t i = 0; i < Friendship::kMaxPerPerson; ++i) {
        ASSERT_EQ(run(friend_rules_.befriend(kAnn, PersonId{1'000 + i})), std::nullopt);
        ASSERT_EQ(block(kAnn, PersonId{1'000 + i}), std::nullopt);
        ASSERT_EQ(run(friend_rules_.befriend(kBob, PersonId{1'000 + i})), std::nullopt);
    }
    EXPECT_EQ(block(kAnn, kCat), Refusal::TooMany);
    EXPECT_EQ(run(friend_rules_.befriend(kBob, kCat)), Refusal::TooMany);

    for (std::uint64_t i = 0; i < Friendship::kMaxWaiting; ++i) {
        ASSERT_EQ(run(friend_rules_.befriend(PersonId{1'000 + i}, kCat)), std::nullopt);
    }
    EXPECT_EQ(run(friend_rules_.befriend(kDan, kCat)), Refusal::TooMany);
    EXPECT_EQ(run(friend_rules_.befriend(kCat, kDan)), std::nullopt)
        << "strangers who ask do not use up the places of friends";
    EXPECT_EQ(run(friend_rules_.befriend(kCat, PersonId{1'000})), std::nullopt);
}

}  // namespace
}  // namespace vw::land
