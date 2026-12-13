#include "../Core/RoundTrip.hpp"

#include <VWShared/Packets/Chat/VWChatMessagePacket.hpp>

namespace vw::packets {
namespace {

TEST(VWChatMessagePacketTest, ArrivesAsItWasWithoutASeal) {
    const VWChatMessagePacket packet{{.id = MessageId{~std::uint64_t{0}},
                                      .audience = GroupId{5},
                                      .from = PersonId{6},
                                      .name = "Zoë",
                                      .sent_at_ms = 1'700'000'000'000,
                                      .text = "Hello"}};
    const auto arrived = round_trip(packet);
    ASSERT_TRUE(arrived);
    EXPECT_EQ(arrived->message(), packet.message());
    expect_harmless(packet);
}

TEST(VWChatMessagePacketTest, BringsItsSeal) {
    const VWChatMessagePacket packet{{.id = MessageId{1},
                                      .audience = chat::Nearby{},
                                      .from = PersonId{6},
                                      .name = "Ann",
                                      .sent_at_ms = 0,
                                      .text = "Hello",
                                      .seal = {0, ~std::uint64_t{0}}}};
    const auto arrived = round_trip(packet);
    ASSERT_TRUE(arrived);
    EXPECT_EQ(arrived->message(), packet.message());
}

TEST(VWChatMessagePacketTest, AHeadsetShowsOnlyPlainText) {
    EXPECT_FALSE(round_trip(VWChatMessagePacket{{.id = MessageId{1},
                                                 .audience = chat::Nearby{},
                                                 .from = PersonId{6},
                                                 .name = "Ann",
                                                 .sent_at_ms = 0,
                                                 .text = "\u2067x"}}));
}

}  // namespace
}  // namespace vw::packets
