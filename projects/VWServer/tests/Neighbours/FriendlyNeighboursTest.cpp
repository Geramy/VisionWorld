#include "NeighbourTown.hpp"

namespace vw::server {
namespace {

using StrangeNeighboursTest = NeighbourTown;

TEST_F(StrangeNeighboursTest, NobodyLearnsWhereAStrangerIs) {
    ask(kAnn, land::AskFriend{person(kBob)});
    stand(kCat, kSpawn);
    for (const auto end = now_ + std::chrono::minutes{10}; now_ < end;) {
        look();
    }
    EXPECT_EQ(neighbours(kAnn).size(), 2U);
    EXPECT_TRUE(is_heard());
    EXPECT_TRUE(transport_.introduced.empty()) << "Bob has not agreed to be a friend";
}

TEST_F(StrangeNeighboursTest, AWorldCanJoinNobody) {
    neighbours_ = NeighbourDesk{{.joins_friends = false}};
    talk();
    befriend();
    look();
    EXPECT_TRUE(is_heard());
    EXPECT_TRUE(transport_.introduced.empty());
}

/// Ann and Bob are friends, and neither is a friend of Cat.
class FriendlyNeighboursTest : public NeighbourTown {
protected:
    void SetUp() override {
        NeighbourTown::SetUp();
        befriend();
        look();
    }

    using All = std::vector<net::Acquaintance>;
    [[nodiscard]] bool are_joined() {
        return transport_.introduced[kAnn] == All{{player(kBob), kBob}} &&
               transport_.introduced[kBob] == All{{player(kAnn), kAnn}};
    }
    [[nodiscard]] bool are_parted() {
        return transport_.introduced[kAnn].empty() && transport_.introduced[kBob].empty();
    }

    /// When Ann was introduced again within this time.
    std::vector<int> introductions_in(std::chrono::seconds time) {
        std::vector<int> all;
        for (int second = 1; second <= time.count(); ++second) {
            transport_.introduced.clear();
            look();
            if (transport_.introduced.contains(kAnn)) {
                all.push_back(second);
            }
        }
        return all;
    }
};

TEST_F(FriendlyNeighboursTest, TheNetworkJoinsThemAndNobodyElse) {
    EXPECT_TRUE(are_joined());
    stand(kCat, kSpawn);
    look();
    EXPECT_EQ(neighbours(kAnn).size(), 2U);
    EXPECT_TRUE(are_joined());
    EXPECT_FALSE(transport_.introduced.contains(kCat));
}

TEST_F(FriendlyNeighboursTest, TheyArePartedWhenTheyWalkAway) {
    stand(kBob, moved_by(kSpawn, {100, 0, 0}));
    look();
    EXPECT_TRUE(are_parted());
    stand(kBob, kSpawn);
    look();
    EXPECT_TRUE(are_joined());
}

TEST_F(FriendlyNeighboursTest, TheyArePartedAtOnceWhenTheFriendshipEnds) {
    ask(kBob, land::EndFriendship{person(kAnn)});
    look();
    EXPECT_TRUE(are_parted());
    EXPECT_TRUE(is_heard()) << "they stand together as strangers";
}

TEST_F(FriendlyNeighboursTest, TheyArePartedAtOnceByABlock) {
    ask(kBob, land::BlockPerson{person(kAnn), "Ann"});
    look();
    EXPECT_TRUE(are_parted());
    EXPECT_FALSE(is_heard());
}

TEST_F(FriendlyNeighboursTest, IntroductionsAreRenewedLongBeforeTheyEnd) {
    EXPECT_EQ(introductions_in(net::Acquaintance::kLasts / 2), (std::vector{60, 120}));
}

TEST_F(FriendlyNeighboursTest, WhomTheNetworkDoesNotKnowYetIsIntroducedAgainSoonAndThenRarely) {
    transport_.knows_all = false;
    stand(kBob, moved_by(kSpawn, {100, 0, 0}));
    look();
    stand(kBob, kSpawn);
    look();
    EXPECT_EQ(introductions_in(std::chrono::seconds{100}), (std::vector{3, 9, 21, 45, 93}));
    transport_.knows_all = true;
    // A minute after the last of them.
    EXPECT_EQ(introductions_in(std::chrono::seconds{120}), (std::vector{53, 113}));
}

}  // namespace
}  // namespace vw::server
