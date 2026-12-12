#include <VWShared/Packets/Groups/VWGroupRequestPacket.hpp>

#include "../Core/RoundTrip.hpp"

namespace vw::packets {
namespace {

using namespace land;

TEST(VWGroupRequestPacketTest, KeepsEveryDeed) {
    const GroupId group{3};
    const PersonId person{4};
    for (const auto& deed :
         {GroupRequest{FoundGroup{.name = "Friends of the park"}},
          GroupRequest{InvitePerson{.group = group, .person = person}},
          GroupRequest{JoinGroup{.group = group}},
          GroupRequest{RemoveMember{.group = group, .person = person}},
          GroupRequest{AssignRole{.group = group, .person = person, .role = RoleId::Head}},
          GroupRequest{DissolveGroup{.group = group}}}) {
        const auto parsed = round_trip(VWGroupRequestPacket{8, deed});
        ASSERT_TRUE(parsed) << deed.index();
        EXPECT_EQ(parsed->request(), 8U);
        EXPECT_EQ(parsed->deed(), deed) << deed.index();
        expect_harmless(VWGroupRequestPacket{8, deed});
    }
}

}  // namespace
}  // namespace vw::packets
