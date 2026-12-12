#include <VWShared/Packets/Session/VWLeavePacket.hpp>
#include <VWShared/Packets/Session/VWPlayerJoinedPacket.hpp>
#include <VWShared/Packets/Session/VWPlayerLeftPacket.hpp>

#include <gtest/gtest.h>

namespace vw::packets {
namespace {

template <PacketType Packet>
std::optional<Packet> round_trip(const Packet& packet) {
    const auto frame = packet.to_frame();
    return Packet::parse(ByteView{frame}.subspan(1));
}

TEST(VWPlayerPresencePacketsTest, KeepEveryValue) {
    const auto joined = round_trip(VWPlayerJoinedPacket{PlayerId{8}, "Grace"});
    ASSERT_TRUE(joined);
    EXPECT_EQ(joined->player(), PlayerId{8});
    EXPECT_EQ(joined->display_name(), "Grace");

    const auto left = round_trip(VWPlayerLeftPacket{PlayerId{8}});
    ASSERT_TRUE(left);
    EXPECT_EQ(left->player(), PlayerId{8});

    EXPECT_TRUE(round_trip(VWLeavePacket{}));
}

TEST(VWPlayerPresencePacketsTest, RejectTheWrongSize) {
    const ByteBuffer byte(1);
    EXPECT_FALSE(VWLeavePacket::parse(byte));
    EXPECT_FALSE(VWPlayerLeftPacket::parse(byte));
    EXPECT_FALSE(round_trip(VWPlayerJoinedPacket{PlayerId{1}, std::string(65, 'a')}));
}

}  // namespace
}  // namespace vw::packets
