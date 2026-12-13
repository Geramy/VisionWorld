#include <VWClientCore/Friends/KnownFriends.hpp>

#include "../World/Cities.hpp"

#include <gtest/gtest.h>

namespace vw::client {
namespace {

using land::FriendState;

constexpr PersonId kAnn{1};
constexpr PersonId kBob{2};
constexpr PersonId kCat{3};

packets::VWFriendsPacket friends(std::vector<land::OwnFriend> all) {
    return packets::VWFriendsPacket{
        {.friends = std::move(all), .blocked = {{kCat, "Cat"}}, .openness = {}}};
}

TEST(KnownFriendsTest, KnowsWhoIsWhat) {
    KnownFriends known;
    EXPECT_EQ(known.state_of(kAnn), std::nullopt);
    known(friends({{kAnn, "Ann", FriendState::Friends, {}}, {kBob, "Bob", FriendState::TheyAsked, {}}}));
    EXPECT_EQ(known.state_of(kAnn), FriendState::Friends);
    EXPECT_EQ(known.state_of(kBob), FriendState::TheyAsked);
    EXPECT_EQ(known.request_count(), 1U);
    EXPECT_TRUE(known.has_blocked(kCat));
    EXPECT_FALSE(known.has_blocked(kBob));
    EXPECT_FALSE(known.presence_of(kAnn).is_online);
}

TEST(KnownFriendsTest, ForgetsWhereSomeoneIsWhoIsNoLongerAFriend) {
    KnownFriends known;
    known(friends({{kAnn, "Ann", FriendState::Friends, {}}}));
    const auto before = known.change_count();
    known(packets::VWFriendPresencePacket{
        kAnn, {.is_online = true, .city = kCities.at(1, 2), .city_name = "Ulm", .player = {}}});
    EXPECT_GT(known.change_count(), before);
    EXPECT_EQ(known.presence_of(kAnn).city_name, "Ulm");
    known(friends({{kAnn, "Anna", FriendState::Friends, {}}}));
    EXPECT_TRUE(known.presence_of(kAnn).is_online) << "another name changes nothing about that";
    known(friends({{kAnn, "Anna", FriendState::YouAsked, {}}}));
    EXPECT_EQ(known.presence_of(kAnn), land::FriendPresence{});
}

}  // namespace
}  // namespace vw::client
