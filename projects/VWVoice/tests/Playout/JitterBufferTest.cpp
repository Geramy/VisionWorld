#include <VWVoice/Codec/Sound.hpp>
#include <VWVoice/Playout/JitterBuffer.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <vector>

namespace vw::voice {
namespace {

using Kind = JitterBuffer::Next::Kind;
using std::chrono::milliseconds;

class JitterBufferTest : public testing::Test {
protected:
    /// A packet that was recorded at its step and took `delay`.
    void arrive(int step, milliseconds delay = milliseconds{30}, bool begins = false,
                std::uint8_t stream = 1) {
        const wire::VoiceFrame frame{static_cast<std::uint16_t>(step), stream,
                                     static_cast<std::uint8_t>(begins ? 1 : 0)};
        buffer_.put({packets::VWVoicePacket{frame, ByteBuffer(1)}, start_ + step * kStep + delay});
    }

    [[nodiscard]] JitterBuffer::Next take(int step, milliseconds later = milliseconds{70}) {
        return buffer_.take(start_ + step * kStep + later);
    }

    JitterBuffer buffer_;
    TimePoint start_ = TimePoint{} + std::chrono::hours{1};
};

TEST_F(JitterBufferTest, WaitsAMomentAndThenPlaysInOrder) {
    arrive(0, milliseconds{30}, true);
    EXPECT_EQ(take(0, milliseconds{60}).kind, Kind::Silence);
    const auto first = take(0);
    EXPECT_EQ(first.kind, Kind::Sound);
    EXPECT_TRUE(first.begins);
    // 2 overtakes 1.
    arrive(2);
    arrive(1, milliseconds{55});
    for (int step = 1; step <= 2; ++step) {
        const auto next = take(step);
        ASSERT_EQ(next.kind, Kind::Sound);
        EXPECT_EQ(next.packet->step, step);
        EXPECT_FALSE(next.begins);
    }
    EXPECT_EQ(buffer_.tally().played, 3U);
}

TEST_F(JitterBufferTest, MakesUpForLostPackets) {
    for (const int step : {0, 1, 3, 6}) {
        arrive(step, milliseconds{30}, step == 0);
    }
    const std::vector kinds{Kind::Sound,   Kind::Sound,   Kind::Recover, Kind::Sound,
                            Kind::Conceal, Kind::Recover, Kind::Sound};
    for (int step = 0; step < 7; ++step) {
        EXPECT_EQ(take(step).kind, kinds[static_cast<std::size_t>(step)]) << step;
    }
}

TEST_F(JitterBufferTest, LatePacketsArePlayedLaterAndNotLost) {
    arrive(0, milliseconds{30}, true);
    EXPECT_EQ(take(0).kind, Kind::Sound);
    EXPECT_EQ(take(1).kind, Kind::Conceal);
    EXPECT_EQ(take(2).kind, Kind::Conceal);
    arrive(1, milliseconds{100});
    arrive(2, milliseconds{80});
    EXPECT_EQ(take(3).packet->step, 1);
    EXPECT_EQ(take(4).packet->step, 2);
}

TEST_F(JitterBufferTest, FallsSilentWithTheSpeakerAndStartsAgain) {
    arrive(0, milliseconds{30}, true);
    EXPECT_EQ(take(0).kind, Kind::Sound);
    for (int step = 1; step <= 5; ++step) {
        EXPECT_EQ(take(step).kind, Kind::Conceal);
    }
    EXPECT_EQ(take(6).kind, Kind::Silence);
    arrive(400, milliseconds{30}, true);
    EXPECT_EQ(take(399).kind, Kind::Silence);
    const auto next = take(400);
    EXPECT_EQ(next.kind, Kind::Sound);
    EXPECT_TRUE(next.begins);
}

TEST_F(JitterBufferTest, PlaysSoonerAgainAfterTheConnectionGotBetter) {
    // Everything came at once at first, so playing starts late.
    for (int step = 0; step < 8; ++step) {
        arrive(step, milliseconds{190 - 20 * step}, step == 0);
    }
    constexpr int kSteps = 2'500;
    int newest_played = 0;
    for (int step = 0; step < kSteps; ++step) {
        // It arrives 10 ms before this call.
        arrive(step + 8);
        const auto next = take(step, milliseconds{200});
        ASSERT_TRUE(next.kind == Kind::Sound || next.kind == Kind::Merge);
        newest_played = (next.kind == Kind::Merge ? next.after : next.packet)->step;
    }
    EXPECT_GE(buffer_.tally().merged, 4U);
    const auto waiting = kSteps - 1 + 8 - newest_played;
    EXPECT_LE(waiting, 3);
    EXPECT_GE(waiting, 1);
}

TEST_F(JitterBufferTest, KeepsWaitingWhileTheLinePausesAgainAndAgain) {
    // As a headset does over Wi-Fi: a pause every 520 ms, and each third one is long.
    const auto arrival = [](int step) {
        const auto sent = step * kStep + milliseconds{30};
        const auto number = sent / milliseconds{520};
        const auto end = number * milliseconds{520} + milliseconds{number % 3 == 2 ? 140 : 80};
        return std::max<milliseconds>(sent, end);
    };
    int arrived = 0;
    std::uint64_t missing_at_first = 0;
    for (int step = 0; step < 3'000; ++step) {
        for (; arrival(arrived) <= step * kStep + milliseconds{70}; ++arrived) {
            arrive(arrived, arrival(arrived) - arrived * kStep, arrived == 0);
        }
        static_cast<void>(take(step));
        if (step == 150) {
            missing_at_first = buffer_.tally().concealed;
        }
    }
    EXPECT_EQ(buffer_.tally().concealed, missing_at_first);
    EXPECT_GE(buffer_.tally().played, 2'980U);
}

TEST_F(JitterBufferTest, CountsOnPastTheLargestNumber) {
    for (int step = 65'500; step < 65'600; ++step) {
        arrive(step, milliseconds{30}, step == 65'500);
        const auto next = take(step);
        ASSERT_EQ(next.kind, Kind::Sound);
        ASSERT_EQ(next.packet->step, static_cast<std::uint16_t>(step));
    }
    EXPECT_EQ(buffer_.tally().useless, 0U);
}

TEST_F(JitterBufferTest, SwitchingTheMicrophoneOnAgainStartsAnew) {
    arrive(5'000, milliseconds{30}, true);
    EXPECT_EQ(take(5'000).kind, Kind::Sound);
    buffer_.put({packets::VWVoicePacket{wire::VoiceFrame{0, 2, 1}, ByteBuffer(1)},
                 start_ + 5'010 * kStep});
    EXPECT_TRUE(take(5'013).begins);
}

TEST_F(JitterBufferTest, PacketsTwiceOrFarApartDoNoHarm) {
    arrive(0, milliseconds{30}, true);
    arrive(0);
    EXPECT_EQ(buffer_.tally().useless, 1U);
    EXPECT_EQ(take(0).kind, Kind::Sound);
    arrive(0);
    EXPECT_EQ(buffer_.tally().useless, 2U);
    for (int i = 0; i < 100'000; ++i) {
        arrive(i * 7'919 % 65'536, milliseconds{i % 300}, i % 3 == 0,
               static_cast<std::uint8_t>(i % 251 == 0 ? 2 : 1));
        static_cast<void>(take(i));
    }
}

}  // namespace
}  // namespace vw::voice
