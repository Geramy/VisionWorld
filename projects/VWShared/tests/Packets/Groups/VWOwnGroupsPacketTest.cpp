#include <VWShared/Packets/Groups/VWOwnGroupsPacket.hpp>

#include <VWShared/Packets/Core/FrameLimits.hpp>

#include "../Core/RoundTrip.hpp"

#include <string>

namespace vw::packets {
namespace {

TEST(VWOwnGroupsPacketTest, KeepsGroupsAndInvitations) {
    const std::vector<land::OwnGroup> groups{
        {.group = GroupId{1}, .name = "One", .role = land::RoleId::Head, .is_invitation = false},
        {.group = GroupId{2}, .name = "Two", .role = land::RoleId::Member, .is_invitation = true}};
    const VWOwnGroupsPacket packet{groups};
    EXPECT_EQ(round_trip(packet)->groups(), groups);
    EXPECT_TRUE(round_trip(VWOwnGroupsPacket{{}})->groups().empty());
    expect_harmless(packet);
}

TEST(VWOwnGroupsPacketTest, FitsWhateverSomeoneJoins) {
    const std::vector<land::OwnGroup> many(
        1'000, {.group = GroupId{1}, .name = std::string(64, 'n'), .role = {}, .is_invitation = {}});
    const VWOwnGroupsPacket packet{many};
    EXPECT_LE(packet.to_frame().size(), kMaxReliableFrameBytes);
    EXPECT_EQ(round_trip(packet)->groups().size(), VWOwnGroupsPacket::kMaxGroups);
}

}  // namespace
}  // namespace vw::packets
