#include "../Ownership/LandTown.hpp"

#include <VWLand/Mail/MemoryMailStore.hpp>
#include <VWServer/Community/CommunityDesk.hpp>

#include <optional>
#include <tuple>

namespace vw::server {
namespace {

using namespace land;

/// Ann and Bob stand together, Cat is far away.
class FriendsDeskTest : public LandTown {
protected:
    void SetUp() override {
        LandTown::SetUp();
        community_.emplace(*desk_, std::make_shared<MemoryMailStore>(), world_rules_);
        for (const auto peer : {kAnn, kBob, kCat}) {
            ASSERT_TRUE(enter(peer));
        }
        stand(kCat, kCities.place(7, 7, {100, 0, 100}));
        pass();
    }

    /// Everyone gets their turn.
    void pass() {
        auto orders = step();
        for (int i = 0; i < 15; ++i) {
            community_->step(transport_, sessions_, orders, now_);
            orders.stored.clear();
        }
    }

    /// Empty when it is done.
    std::optional<Refusal> ask(PeerId peer, const FriendRequest& deed) {
        const auto request = ++requests_;
        community_->hear(transport_, *sessions_.find(peer),
                        packets::VWFriendRequestPacket{request, deed}, sessions_, ground_, now_);
        pass();
        return heard(peer).answers.at(request).refusal();
    }

    void befriend(PeerId one, PeerId other) {
        EXPECT_EQ(ask(one, AskFriend{person(other)}), std::nullopt);
        EXPECT_EQ(ask(other, AskFriend{person(one)}), std::nullopt);
    }

    [[nodiscard]] std::optional<FriendState> state(PeerId peer, PeerId other) {
        for (const auto& one : heard(peer).friends.friends) {
            if (one.person == person(other)) {
                return one.state;
            }
        }
        return std::nullopt;
    }
    [[nodiscard]] FriendPresence presence(PeerId peer, PeerId other) {
        const auto& all = heard(peer).presences;
        const auto found = all.find(person(other));
        return found == all.end() ? FriendPresence{} : found->second;
    }

    WorldRules world_rules_;
    std::optional<CommunityDesk<MemoryLandStore, MemoryMailStore>> community_;

private:
    /// Far from the numbers that LandTown gives out.
    std::uint32_t requests_ = 1'000;
};

TEST_F(FriendsDeskTest, AFriendshipGoesFromAskingToBoth) {
    EXPECT_EQ(ask(kAnn, AskFriend{person(kBob)}), std::nullopt);
    EXPECT_EQ(state(kAnn, kBob), FriendState::YouAsked);
    EXPECT_EQ(state(kBob, kAnn), FriendState::TheyAsked);
    EXPECT_FALSE(presence(kAnn, kBob).is_online) << "they are no friends yet";
    EXPECT_EQ(ask(kBob, AskFriend{person(kAnn)}), std::nullopt);
    EXPECT_EQ(state(kAnn, kBob), FriendState::Friends);
    EXPECT_EQ(state(kBob, kAnn), FriendState::Friends);
    EXPECT_TRUE(presence(kAnn, kBob).is_online);
    EXPECT_EQ(presence(kAnn, kBob).city, std::nullopt) << "nobody said that they may know";
    EXPECT_EQ(presence(kAnn, kBob).player, std::nullopt);

    EXPECT_EQ(ask(kBob, EndFriendship{person(kAnn)}), std::nullopt);
    EXPECT_EQ(state(kAnn, kBob), std::nullopt);
    EXPECT_EQ(state(kBob, kAnn), std::nullopt);
}

TEST_F(FriendsDeskTest, NobodyFindsPeopleByTryingNumbers) {
    EXPECT_EQ(ask(kAnn, AskFriend{person(kCat)}), Refusal::NoSuchPerson);
    EXPECT_EQ(ask(kAnn, AskFriend{PersonId{12'345}}), Refusal::NoSuchPerson);

    const auto club = LandTown::ask(kCat, FoundGroup{"Club"}).made();
    ASSERT_FALSE(LandTown::ask(kCat, InvitePerson{GroupId{club}, person(kAnn)}).refusal());
    EXPECT_EQ(ask(kAnn, AskFriend{person(kCat)}), Refusal::NoSuchPerson) << "only invited";
    ASSERT_FALSE(LandTown::ask(kAnn, JoinGroup{GroupId{club}}).refusal());
    EXPECT_EQ(ask(kAnn, AskFriend{person(kCat)}), std::nullopt);
    EXPECT_EQ(ask(kCat, AskFriend{person(kAnn)}), std::nullopt) << "answers from anywhere";
}

TEST_F(FriendsDeskTest, FriendsSeeAsMuchAsTheyAreLet) {
    befriend(kAnn, kBob);
    EXPECT_FALSE(community_->welcome_for(*sessions_.find(kAnn))(*sessions_.find(kBob)));
    EXPECT_EQ(ask(kBob, OpenToFriends{Openness::City}), std::nullopt);
    EXPECT_EQ(heard(kBob).friends.openness, Openness::City);
    const auto& country = presence(kAnn, kBob).city;
    ASSERT_TRUE(country);
    const auto away = metres_between(position_of(country->middle), sessions_.find(kBob)->avatar().position());
    EXPECT_LT(away, 1'000.0F) << "a square of open country";
    EXPECT_GT(away, 5.0F) << "that does not say where they stand";
    EXPECT_EQ(presence(kAnn, kBob).city_name, "");
    EXPECT_EQ(presence(kAnn, kBob).player, std::nullopt);
    EXPECT_EQ(presence(kBob, kAnn).city, std::nullopt) << "Ann shows nothing";

    EXPECT_EQ(ask(kBob, OpenToFriend{person(kAnn), Openness::Visits}), std::nullopt);
    EXPECT_EQ(presence(kAnn, kBob).player, sessions_.find(kBob)->player());
    EXPECT_TRUE(community_->welcome_for(*sessions_.find(kAnn))(*sessions_.find(kBob)));
    EXPECT_FALSE(community_->welcome_for(*sessions_.find(kCat))(*sessions_.find(kBob)));

    claim(kCat, kCities.at(5, 5));
    stand(kBob, kCities.place(5, 5, {9, 0, 9}));
    pass();
    EXPECT_EQ(presence(kAnn, kBob).city, (kCities.at(5, 5)));
    EXPECT_EQ(presence(kAnn, kBob).city_name, "City");

    EXPECT_EQ(ask(kBob, OpenToFriend{person(kAnn), Openness::Nothing}), std::nullopt);
    EXPECT_EQ(presence(kAnn, kBob), (FriendPresence{.is_online = true, .city = {}, .city_name = {}, .player = {}}));
}

TEST_F(FriendsDeskTest, AFriendWhoLeavesIsAway) {
    befriend(kAnn, kBob);
    desk_->left(kBob);
    community_->left(kBob);
    sessions_.leave(kBob);
    pass();
    EXPECT_FALSE(presence(kAnn, kBob).is_online);
    EXPECT_EQ(state(kAnn, kBob), FriendState::Friends);
}

/// To Bob, being blocked by a friend looks like that friend ending the friendship.
TEST_F(FriendsDeskTest, ABlockLooksLikeTheEndOfAFriendship) {
    stand(kCat, kSpawn);
    const auto what_bob_hears = [&](const FriendRequest& deed, PeerId other) {
        befriend(other, kBob);
        const auto before = heard(kBob).friend_packets;
        EXPECT_EQ(ask(other, deed), std::nullopt);
        const auto more = heard(kBob).friend_packets - before;
        const auto first = ask(kBob, AskFriend{person(other)});
        const auto second = ask(kBob, AskFriend{person(other)});
        return std::tuple{more, first, second, state(kBob, other), presence(kBob, other).is_online};
    };
    const auto ended = what_bob_hears(EndFriendship{person(kBob)}, kCat);
    const auto blocked = what_bob_hears(BlockPerson{person(kBob), "Bob"}, kAnn);
    EXPECT_EQ(ended, blocked);
    EXPECT_EQ(state(kCat, kBob), FriendState::TheyAsked);
    EXPECT_EQ(state(kAnn, kBob), std::nullopt) << "Ann hears nothing of the blocked person";
    ASSERT_EQ(heard(kAnn).friends.blocked.size(), 1U);
    EXPECT_EQ(heard(kAnn).friends.blocked.front().name, "Bob");
    EXPECT_TRUE(heard(kBob).friends.blocked.empty());
    EXPECT_EQ(ask(kAnn, AskFriend{person(kBob)}), Refusal::YouBlocked);

    EXPECT_EQ(ask(kAnn, UnblockPerson{person(kBob)}), std::nullopt);
    EXPECT_EQ(state(kAnn, kBob), FriendState::TheyAsked);
}

TEST_F(FriendsDeskTest, ABlockedPersonHearsNothingWhenTheyHadNothingToDoWithEachOther) {
    const auto before = heard(kBob).friend_packets;
    EXPECT_EQ(ask(kAnn, BlockPerson{person(kBob), "Bob"}), std::nullopt);
    EXPECT_EQ(heard(kBob).friend_packets, before);
}

TEST_F(FriendsDeskTest, NobodyCanAskAgainAndAgain) {
    for (std::size_t i = 0; i < world_rules_.friend_requests_in_a_row; ++i) {
        ASSERT_EQ(ask(kAnn, AskFriend{person(kBob)}), std::nullopt);
        ASSERT_EQ(ask(kBob, EndFriendship{person(kAnn)}), std::nullopt);
    }
    EXPECT_EQ(ask(kAnn, AskFriend{person(kBob)}), Refusal::TooOften);
    EXPECT_EQ(ask(kBob, AskFriend{person(kAnn)}), std::nullopt) << "others still can";
    EXPECT_EQ(ask(kAnn, AskFriend{person(kBob)}), std::nullopt) << "and an answer always goes";
}

TEST_F(FriendsDeskTest, GuestsHaveNoFriends) {
    constexpr PeerId kGuest{9};
    ASSERT_TRUE(enter(kGuest, std::nullopt, DeviceKey{9}));
    EXPECT_EQ(ask(kGuest, AskFriend{person(kAnn)}), Refusal::NoSuchPerson);
    EXPECT_EQ(ask(kGuest, BlockPerson{person(kAnn), "Ann"}), Refusal::NoSuchPerson);
    EXPECT_EQ(heard(kGuest).friend_packets, 0U);
}

}  // namespace
}  // namespace vw::server
