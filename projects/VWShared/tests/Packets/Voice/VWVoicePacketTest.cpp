#include <VWShared/Packets/Voice/VWVoicePacket.hpp>

#include <gtest/gtest.h>

namespace vw::packets {
namespace {

ByteBuffer frame_with(std::uint8_t begins, std::size_t sound_bytes) {
    return VWVoicePacket{wire::VoiceFrame{65'535, 7, begins},
                         ByteBuffer(sound_bytes, std::byte{0x5A})}
        .to_frame();
}

std::optional<VWVoicePacket> parsed(const ByteBuffer& frame) {
    return VWVoicePacket::parse(ByteView{frame}.subspan(1));
}

TEST(VWVoicePacketTest, ComesBackAsItWasSent) {
    const auto frame = frame_with(1, 80);
    // What the bandwidth of voice is reckoned with.
    EXPECT_EQ(frame.size(), 80U + 5U);

    const auto packet = parsed(frame);
    ASSERT_TRUE(packet);
    EXPECT_EQ(packet->frame().step(), 65'535);
    EXPECT_EQ(packet->frame().stream(), 7);
    EXPECT_EQ(packet->frame().begins(), 1);
    EXPECT_EQ(packet->sound().size(), 80U);
}

TEST(VWVoicePacketTest, RefusesWhatCannotBeVoice) {
    EXPECT_FALSE(parsed(frame_with(0, 0)));
    EXPECT_FALSE(parsed(frame_with(2, 80)));
    EXPECT_FALSE(parsed(frame_with(0, VWVoicePacket::kMaxSoundBytes + 1)));
    EXPECT_TRUE(parsed(frame_with(0, VWVoicePacket::kMaxSoundBytes)));
    EXPECT_FALSE(VWVoicePacket::parse({}));
    EXPECT_FALSE(parsed(ByteBuffer(4)));
}

}  // namespace
}  // namespace vw::packets
