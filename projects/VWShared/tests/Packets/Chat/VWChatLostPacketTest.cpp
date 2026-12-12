#include "../Core/RoundTrip.hpp"

#include <VWShared/Packets/Chat/VWChatLostPacket.hpp>

namespace vw::packets {
namespace {

TEST(VWChatLostPacketTest, ArrivesAsItWas) {
    const VWChatLostPacket packet{MessageId{~std::uint64_t{0}}, PersonId{4}, 1'700'000'000'000};
    const auto arrived = round_trip(packet);
    ASSERT_TRUE(arrived);
    EXPECT_EQ(arrived->message(), packet.message());
    EXPECT_EQ(arrived->audience(), packet.audience());
    EXPECT_EQ(arrived->sent_at_ms(), packet.sent_at_ms());
    expect_harmless(packet);
}

}  // namespace
}  // namespace vw::packets
