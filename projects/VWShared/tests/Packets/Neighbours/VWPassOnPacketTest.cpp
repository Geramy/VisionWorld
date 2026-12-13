#include <VWShared/Packets/Neighbours/VWPassOnPacket.hpp>

#include <gtest/gtest.h>

namespace vw::packets {
namespace {

std::optional<VWPassOnPacket> sent(std::size_t bytes, PacketId what = PacketId::Voice) {
    const auto frame =
        VWPassOnPacket{PlayerId{7}, ByteBuffer(bytes, static_cast<std::byte>(what))}.to_frame();
    return VWPassOnPacket::parse(ByteView{frame}.subspan(1));
}

TEST(VWPassOnPacketTest, ComesBackAsItWasSent) {
    const auto packet = sent(90);
    ASSERT_TRUE(packet);
    EXPECT_EQ(packet->player(), PlayerId{7});
    EXPECT_EQ(packet->frame(), ByteBuffer(90, std::byte{0x30}));
}

TEST(VWPassOnPacketTest, CarriesNothingEmptyOrLarge) {
    EXPECT_FALSE(sent(0));
    EXPECT_TRUE(sent(VWPassOnPacket::kMaxFrameBytes));
    EXPECT_FALSE(sent(VWPassOnPacket::kMaxFrameBytes + 1));
    EXPECT_FALSE(VWPassOnPacket::parse(ByteBuffer(7)));
}

TEST(VWPassOnPacketTest, CarriesNothingButVoices) {
    for (const auto what : {PacketId::Pose, PacketId::Move, PacketId::PassOn}) {
        EXPECT_FALSE(sent(90, what));
    }
}

}  // namespace
}  // namespace vw::packets
