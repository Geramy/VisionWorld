#include <VWShared/Packets/Voice/VWVoiceStatePacket.hpp>

#include <gtest/gtest.h>

namespace vw::packets {
namespace {

using State = VWVoiceStatePacket::State;

std::optional<State> sent(const State& state) {
    const auto frame = VWVoiceStatePacket{state}.to_frame();
    const auto packet = VWVoiceStatePacket::parse(ByteView{frame}.subspan(1));
    return packet ? std::optional{packet->state()} : std::nullopt;
}

TEST(VWVoiceStatePacketTest, ComesBackAsItWasSent) {
    for (const auto& state :
         {State{}, State{true, true, {}}, State{false, true, {PlayerId{3}, PlayerId{~0ULL}}}}) {
        EXPECT_EQ(sent(state), state);
    }
}

TEST(VWVoiceStatePacketTest, RefusesAnythingElse) {
    const auto with = [](std::size_t size, int first) {
        ByteBuffer payload(size);
        payload[0] = static_cast<std::byte>(first);
        return VWVoiceStatePacket::parse(payload).has_value();
    };
    EXPECT_TRUE(with(2, 1));
    EXPECT_FALSE(with(2, 2));
    EXPECT_FALSE(with(1, 1));
    EXPECT_FALSE(with(9, 1));
    EXPECT_TRUE(with(2 + 8 * net::Neighbour::kMost, 1));
    EXPECT_FALSE(with(2 + 8 * (net::Neighbour::kMost + 1), 1));
}

}  // namespace
}  // namespace vw::packets
