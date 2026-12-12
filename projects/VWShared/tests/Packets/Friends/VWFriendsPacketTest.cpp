#include "../Core/RoundTrip.hpp"

#include <VWShared/Packets/Core/FrameLimits.hpp>
#include <VWShared/Packets/Friends/VWFriendsPacket.hpp>

#include <string>

namespace vw::packets {
namespace {

TEST(VWFriendsPacketTest, ArrivesAsItWas) {
    const land::OwnFriends all{
        .friends = {{PersonId{1}, "Ann", land::FriendState::Friends, land::Openness::City},
                    {PersonId{2}, "B\xC3\xB6", land::FriendState::TheyAsked, std::nullopt},
                    {PersonId{3}, "", land::FriendState::YouAsked, std::nullopt}},
        .blocked = {{PersonId{4}, "Dan"}},
        .openness = land::Openness::Visits};
    const VWFriendsPacket packet{all};
    const auto arrived = round_trip(packet);
    ASSERT_TRUE(arrived);
    EXPECT_EQ(arrived->all(), all);
    expect_harmless(packet);
    EXPECT_TRUE(round_trip(VWFriendsPacket{{}}));
}

TEST(VWFriendsPacketTest, TheLongestListFitsAFrame) {
    land::OwnFriends all;
    const std::string name(64, 'n');
    for (std::uint64_t i = 1; i <= 1'000; ++i) {
        all.friends.push_back({PersonId{i}, name, land::FriendState::YouAsked, std::nullopt});
        all.blocked.push_back({PersonId{i}, name});
    }
    const VWFriendsPacket packet{all};
    EXPECT_LT(packet.to_frame().size(), kMaxReliableFrameBytes);
    const auto arrived = round_trip(packet);
    ASSERT_TRUE(arrived);
    EXPECT_EQ(arrived->all().friends.size(), VWFriendsPacket::kMaxFriends);
    EXPECT_EQ(arrived->all().blocked.size(), VWFriendsPacket::kMaxBlocked);
}

TEST(VWFriendsPacketTest, StatesThatDoNotExistAreRefused) {
    land::OwnFriends all;
    all.friends.push_back({PersonId{1}, "Ann", land::FriendState{3}, std::nullopt});
    EXPECT_FALSE(round_trip(VWFriendsPacket{all}));
    all.friends.front().state = land::FriendState::Friends;
    all.openness = land::Openness{3};
    EXPECT_FALSE(round_trip(VWFriendsPacket{all}));
}

}  // namespace
}  // namespace vw::packets
