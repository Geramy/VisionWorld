#include <VWShared/Packets/Transport/VWKeepAlivePacket.hpp>
#include <VWShared/Packets/Transport/VWUdpTicketPacket.hpp>

#include <gtest/gtest.h>

namespace vw::packets {
namespace {

TEST(TransportPacketsTest, CarryTheTicket) {
    const auto ticket = net::UdpTicket::random();
    const auto frame = VWUdpTicketPacket{ticket}.to_frame();
    const auto parsed = VWUdpTicketPacket::parse(ByteView{frame}.subspan(1));
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->ticket(), ticket);
    EXPECT_NE(net::UdpTicket::random(), ticket);
}

TEST(TransportPacketsTest, RejectTheWrongSize) {
    EXPECT_FALSE(VWUdpTicketPacket::parse(ByteBuffer(15)));
    EXPECT_FALSE(VWUdpTicketPacket::parse(ByteBuffer(17)));
    EXPECT_TRUE(VWKeepAlivePacket::parse({}));
    EXPECT_FALSE(VWKeepAlivePacket::parse(ByteBuffer(1)));
}

}  // namespace
}  // namespace vw::packets
