#include "../Support/Voice.hpp"

#include <VWVoice/Codec/VoiceDecoder.hpp>
#include <VWVoice/People/Talker.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <random>

namespace vw::voice {
namespace {

std::vector<packets::VWVoicePacket> said(Talker& talker, const std::vector<float>& sound) {
    std::vector<packets::VWVoicePacket> packets;
    talker.add(sound, [&](const auto& packet) { packets.push_back(packet); });
    return packets;
}

TEST(VoiceCodecTest, SpeechComesThroughWithinTheBandwidth) {
    Talker talker{1};
    const auto packets = said(talker, Voice::speech(2.0));
    ASSERT_EQ(packets.size(), 100U);

    VoiceDecoder decoder;
    std::vector<float> heard;
    std::size_t bytes = 0;
    for (const auto& packet : packets) {
        StepSound step;
        decoder.decode(packet.sound(), step);
        heard.insert(heard.end(), step.begin(), step.end());
        bytes += packet.sound().size();
    }
    // 32 kbit/s are 80 bytes for each step.
    EXPECT_LE(bytes / packets.size(), 90U);
    const auto second = std::span{heard}.subspan(kSampleRate);
    EXPECT_NEAR(Voice::tone(second, 140.0), 0.09F, 0.03F);
    EXPECT_LT(Voice::tone(second, 190.0), 0.01F);
}

TEST(VoiceCodecTest, SilenceIsNotSent) {
    Talker talker{1};
    static_cast<void>(said(talker, Voice::speech(1.0)));
    // Opus listens a moment longer before it takes a pause for one.
    static_cast<void>(said(talker, Voice::silence(1.0)));
    EXPECT_FALSE(talker.is_speaking());
    EXPECT_TRUE(said(talker, Voice::silence(60.0)).empty());

    const auto again = said(talker, Voice::speech(1.0));
    ASSERT_GE(again.size(), 45U);
    EXPECT_EQ(again[0].frame().begins(), 1);
    EXPECT_EQ(again[1].frame().begins(), 0);
    // The silent steps were counted.
    EXPECT_GE(again[0].frame().step(), 50 + 50 + 3'000);
}

TEST(VoiceCodecTest, TakesSoundInAnyAmounts) {
    Talker whole{1};
    Talker parts{1};
    const auto sound = Voice::speech(0.5);
    const auto expected = said(whole, sound);

    std::vector<packets::VWVoicePacket> packets;
    for (std::size_t at = 0; at < sound.size(); at += 441) {
        const auto part = std::span{sound}.subspan(at, std::min<std::size_t>(441, sound.size() - at));
        parts.add(part, [&](const auto& packet) { packets.push_back(packet); });
    }
    ASSERT_EQ(packets.size(), expected.size());
    EXPECT_EQ(packets.back().to_frame(), expected.back().to_frame());
}

TEST(VoiceCodecTest, AnyBytesMakeSomeSound) {
    std::mt19937 random{7};
    VoiceDecoder decoder;
    for (int i = 0; i < 20'000; ++i) {
        ByteBuffer packet(1 + random() % packets::VWVoicePacket::kMaxSoundBytes);
        std::ranges::generate(packet, [&] { return static_cast<std::byte>(random()); });
        StepSound step;
        step.fill(9.0F);
        if (random() % 4 == 0) {
            decoder.recover(packet, step);
        } else {
            decoder.decode(packet, step);
        }
        ASSERT_TRUE(std::ranges::all_of(step, [](float sample) { return std::abs(sample) <= 1.0F; }));
    }
}

}  // namespace
}  // namespace vw::voice
