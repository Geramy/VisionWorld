#include "../Core/RoundTrip.hpp"

#include <VWShared/Packets/Chat/VWChatAnswerPacket.hpp>

namespace vw::packets {
namespace {

TEST(VWChatAnswerPacketTest, ArrivesAsItWas) {
    const auto sent = VWChatAnswerPacket::sent(3, MessageId{~std::uint64_t{0}}, 1'700'000'000'000);
    const auto arrived = round_trip(sent);
    ASSERT_TRUE(arrived);
    EXPECT_EQ(arrived->request(), 3U);
    EXPECT_EQ(arrived->message(), sent.message());
    EXPECT_EQ(arrived->sent_at_ms(), sent.sent_at_ms());
    EXPECT_FALSE(arrived->refusal());
    expect_harmless(sent);

    const auto refused = round_trip(VWChatAnswerPacket::refused(4, chat::Refusal::Busy));
    ASSERT_TRUE(refused);
    EXPECT_EQ(refused->refusal(), chat::Refusal::Busy);
    EXPECT_FALSE(round_trip(VWChatAnswerPacket::refused(4, chat::Refusal{200})));
}

}  // namespace
}  // namespace vw::packets
