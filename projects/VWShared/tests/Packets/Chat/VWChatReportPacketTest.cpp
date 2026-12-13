#include "../Core/RoundTrip.hpp"

#include <VWShared/Packets/Chat/VWChatReportPacket.hpp>

namespace vw::packets {
namespace {

VWChatReportPacket report(std::size_t messages) {
    const chat::Message message{.id = MessageId{3},
                                .audience = GroupId{5},
                                .from = PersonId{6},
                                .name = "Zoë",
                                .sent_at_ms = 1'700'000'000'000,
                                .text = "Hello",
                                .seal = {~std::uint64_t{0}, 7}};
    return VWChatReportPacket{
        9, {PersonId{6}, chat::ReportReason::Threats, std::vector(messages, message)}};
}

TEST(VWChatReportPacketTest, ArrivesAsItWas) {
    const auto packet = report(chat::Report::kMostMessages);
    const auto arrived = round_trip(packet);
    ASSERT_TRUE(arrived);
    EXPECT_EQ(arrived->request(), 9U);
    EXPECT_EQ(arrived->report(), packet.report());
    expect_harmless(report(1));
}

TEST(VWChatReportPacketTest, CanBeAboutAThing) {
    const VWChatReportPacket packet{
        9, {.person = PersonId{6}, .reason = chat::ReportReason::Sexual, .thing = ThingId{~std::uint64_t{0}}}};
    const auto arrived = round_trip(packet);
    ASSERT_TRUE(arrived);
    EXPECT_EQ(arrived->report(), packet.report());
    expect_harmless(packet);
}

TEST(VWChatReportPacketTest, TooManyMessagesAreNotRead) {
    EXPECT_FALSE(round_trip(report(chat::Report::kMostMessages + 1)));
    EXPECT_FALSE(round_trip(VWChatReportPacket{1, {PersonId{6}, chat::ReportReason{9}, {}}}));
}

}  // namespace
}  // namespace vw::packets
