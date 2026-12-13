#include <VWShared/Packets/Neighbours/VWNeighboursPacket.hpp>

#include <gtest/gtest.h>

namespace vw::packets {
namespace {

std::optional<VWNeighboursPacket> sent(std::vector<PlayerId> players) {
    const auto frame = VWNeighboursPacket{std::move(players)}.to_frame();
    return VWNeighboursPacket::parse(ByteView{frame}.subspan(1));
}

TEST(VWNeighboursPacketTest, ComesBackAsItWasSent) {
    const std::vector players{PlayerId{7}, PlayerId{~0ULL}};
    EXPECT_EQ(sent(players)->players(), players);
    EXPECT_TRUE(sent({})->players().empty()) << "nobody is news as well";
}

TEST(VWNeighboursPacketTest, HasNoMoreThanTheLimit) {
    EXPECT_EQ(sent(std::vector<PlayerId>(20))->players().size(), net::Neighbour::kMost);
    EXPECT_FALSE(VWNeighboursPacket::parse(ByteBuffer(8 * (net::Neighbour::kMost + 1))));
    EXPECT_FALSE(VWNeighboursPacket::parse(ByteBuffer(9)));
}

}  // namespace
}  // namespace vw::packets
