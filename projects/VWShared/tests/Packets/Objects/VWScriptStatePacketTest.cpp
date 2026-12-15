#include <VWShared/Packets/Objects/VWScriptStatePacket.hpp>

#include <gtest/gtest.h>

namespace vw::packets {
namespace {

TEST(VWScriptStatePacketTest, RoundTripsStateDiagnosticsConsoleAndAiReply) {
    things::ScriptState state{};
    state.thing = ThingId{42};
    state.can_edit = true;
    state.is_running = true;
    state.can_undo = true;
    state.source = "print('ready')";
    state.diagnostics.push_back({false, "W001", 4, 2, "Check state after wait"});
    state.console = {"ready"};
    state.cpu_micros = 45;
    state.memory_bytes = 384'000;
    state.ai_status = things::ScriptAiStatus::Ready;
    state.ai_reply = "Added a 3-second auto-close.";
    state.ai_proposed_source = "function onTouch(p) end";
    state.notice = "Saved and running.";

    const auto frame = VWScriptStatePacket{12, state}.to_frame();
    ASSERT_FALSE(frame.empty());
    EXPECT_EQ(frame[0], static_cast<std::byte>(PacketId::ScriptState));
    const auto parsed = VWScriptStatePacket::parse(ByteView{frame}.subspan(1));
    ASSERT_TRUE(parsed.has_value());
    EXPECT_EQ(parsed->request(), 12U);
    EXPECT_EQ(parsed->state(), state);
}

TEST(VWScriptStatePacketTest, RejectsTooManyConsoleLines) {
    things::ScriptState state{};
    state.thing = ThingId{42};
    state.console.assign(things::kMaxScriptConsoleLines + 1, "line");
    const auto frame = VWScriptStatePacket{1, state}.to_frame();
    EXPECT_FALSE(VWScriptStatePacket::parse(ByteView{frame}.subspan(1)).has_value());
}

}  // namespace
}  // namespace vw::packets
