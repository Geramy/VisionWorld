#include "../Core/RoundTrip.hpp"

#include <VWShared/Packets/Friends/VWFriendRequestPacket.hpp>

#include <vector>

namespace vw::packets {
namespace {

TEST(VWFriendRequestPacketTest, EveryRequestArrivesAsItWas) {
    const PersonId bob{~std::uint64_t{0}};
    const std::vector<land::FriendRequest> all{
        land::AskFriend{bob},
        land::EndFriendship{bob},
        land::BlockPerson{bob, "Bob"},
        land::UnblockPerson{bob},
        land::OpenToFriend{bob, land::Openness::Visits},
        land::OpenToFriend{bob, std::nullopt},
        land::OpenToFriends{land::Openness::City},
        land::RemoveMe{},
        land::RemoveMe{bob},
    };
    for (const auto& deed : all) {
        const VWFriendRequestPacket packet{7, deed};
        const auto arrived = round_trip(packet);
        ASSERT_TRUE(arrived);
        EXPECT_EQ(arrived->request(), 7U);
        EXPECT_EQ(arrived->deed(), deed);
        expect_harmless(packet);
    }
}

TEST(VWFriendRequestPacketTest, NobodyCanBeMoreOpenThanThereAreSteps) {
    EXPECT_FALSE(round_trip(VWFriendRequestPacket{1, land::OpenToFriends{land::Openness{3}}}));
    EXPECT_FALSE(
        round_trip(VWFriendRequestPacket{1, land::OpenToFriend{{}, land::Openness{254}}}));
    EXPECT_FALSE(round_trip(VWFriendRequestPacket{1, land::OpenToFriends{land::Openness{255}}}));
}

}  // namespace
}  // namespace vw::packets
