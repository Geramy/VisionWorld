#include "../Core/RoundTrip.hpp"

#include <VWShared/Packets/Chat/VWChatReadPacket.hpp>

namespace vw::packets {
namespace {

TEST(VWChatReadPacketTest, ArrivesAsItWas) {
    const VWChatReadPacket packet{MessageId{~std::uint64_t{0}}};
    const auto arrived = round_trip(packet);
    ASSERT_TRUE(arrived);
    EXPECT_EQ(arrived->message(), packet.message());
    expect_harmless(packet);
}

}  // namespace
}  // namespace vw::packets
