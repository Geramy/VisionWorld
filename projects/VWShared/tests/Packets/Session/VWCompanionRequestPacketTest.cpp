#include <VWShared/Packets/Session/VWCompanionRequestPacket.hpp>

#include <gtest/gtest.h>

namespace vw::packets {
namespace {

TEST(VWCompanionRequestPacketTest, RoundTripsBothRequests) {
    for (bool spawn : {false, true}) {
        const auto bytes = VWCompanionRequestPacket{spawn}.to_frame();
        const auto parsed = VWCompanionRequestPacket::parse(ByteView{bytes}.subspan(1));
        ASSERT_TRUE(parsed);
        EXPECT_EQ(parsed->spawns(), spawn);
    }
}

TEST(VWCompanionRequestPacketTest, RejectsUnknownActionsAndLengths) {
    const ByteBuffer bytes{std::byte{2}, std::byte{0}};
    EXPECT_FALSE(VWCompanionRequestPacket::parse(ByteView{bytes}.first(1)));
    EXPECT_FALSE(VWCompanionRequestPacket::parse(ByteView{bytes}));
    EXPECT_FALSE(VWCompanionRequestPacket::parse({}));
}

}  // namespace
}  // namespace vw::packets
