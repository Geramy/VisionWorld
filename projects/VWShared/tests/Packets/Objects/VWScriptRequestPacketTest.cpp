#include <VWShared/Packets/Objects/VWScriptRequestPacket.hpp>

#include <gtest/gtest.h>

namespace vw::packets {
namespace {

TEST(VWScriptRequestPacketTest, RoundTripsAllFields) {
    things::ScriptRequest req{};
    req.thing = ThingId{99};
    req.action = things::ScriptAction::AskAi;
    req.source = "function onTouch(p) end";
    req.prompt = "Make this door open for friends.";
    req.history = {"user: make a lamp", "assistant: done"};

    const VWScriptRequestPacket packet{7, req};
    const auto frame = packet.to_frame();
    ASSERT_FALSE(frame.empty());
    EXPECT_EQ(frame[0], static_cast<std::byte>(PacketId::ScriptRequest));
    const auto parsed = VWScriptRequestPacket::parse(ByteView{frame}.subspan(1));
    ASSERT_TRUE(parsed.has_value());
    EXPECT_EQ(parsed->request(), 7U);
    EXPECT_EQ(parsed->body(), req);
}

TEST(VWScriptRequestPacketTest, RejectsOversizedSourceAndTruncatedPayload) {
    things::ScriptRequest big{};
    big.thing = ThingId{1};
    big.action = things::ScriptAction::SaveAndRun;
    big.source.assign(things::kMaxScriptBytes + 1, 'a');
    const auto frame = VWScriptRequestPacket{1, big}.to_frame();
    EXPECT_FALSE(VWScriptRequestPacket::parse(ByteView{frame}.subspan(1)).has_value());

    ByteBuffer bad{std::byte{1}, std::byte{2}};
    EXPECT_FALSE(VWScriptRequestPacket::parse(bad).has_value());
}

}  // namespace
}  // namespace vw::packets
