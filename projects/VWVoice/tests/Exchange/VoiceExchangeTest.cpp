#include "../Support/Voice.hpp"

#include <VWShared/Neighbours/LoopbackPeerLink.hpp>
#include <VWVoice/Exchange/VoiceExchange.hpp>

#include <gtest/gtest.h>

#include <atomic>
#include <thread>
#include <vector>

namespace vw::voice {
namespace {

constexpr PlayerId kAnn{1};
constexpr PlayerId kBob{2};

std::vector<net::Neighbour> only(PlayerId player) {
    return {{.player = player, .endpoint = {}, .local_endpoints = {}}};
}

class VoiceExchangeTest : public testing::Test {
protected:
    VoiceExchangeTest() {
        ann_.set_neighbours(only(kBob));
        bob_.set_neighbours(only(kAnn));
    }

    /// Ann's room is filled with sound, whether or not her microphone is on. Returns how
    /// loud it was for Bob in the end.
    float talk(double seconds) {
        const auto sound = Voice::speech(seconds);
        StepSound heard{};
        for (std::size_t at = 0; at + kStepSamples <= sound.size(); at += kStepSamples) {
            ann_.microphone().write(std::span{sound}.subspan(at, kStepSamples));
            now_ += kStep;
            ann_.step(now_);
            bob_.step(now_);
            bob_.play(0, heard, now_);
        }
        return Voice::loudness(heard);
    }

    std::shared_ptr<net::PeerStreet> street_ = std::make_shared<net::PeerStreet>();
    VoiceExchange<net::LoopbackPeerLink> ann_{net::LoopbackPeerLink{kAnn, street_}};
    VoiceExchange<net::LoopbackPeerLink> bob_{net::LoopbackPeerLink{kBob, street_}};
    TimePoint now_ = TimePoint{} + std::chrono::hours{1};
};

TEST_F(VoiceExchangeTest, TheMicrophoneIsOffUntilSomebodySwitchesItOn) {
    EXPECT_EQ(talk(1.0), 0.0F);
    EXPECT_FALSE(ann_.is_speaking());
    EXPECT_EQ(ann_.microphone_loudness(), 0.0F);
    EXPECT_EQ(ann_.packets_spoken(), 0U);
    ann_.switch_microphone(true);
    EXPECT_GT(talk(1.0), 0.02F);
    EXPECT_TRUE(ann_.is_speaking());
    EXPECT_GT(ann_.microphone_loudness(), 0.02F);
    EXPECT_GT(ann_.packets_spoken(), 40U);
    EXPECT_GT(bob_.conversation().loudness_of(kAnn), 0.02F);

    ann_.switch_microphone(false);
    EXPECT_EQ(talk(1.0), 0.0F);
    EXPECT_FALSE(ann_.is_speaking());
    ann_.switch_microphone(true);
    EXPECT_GT(talk(1.0), 0.02F);
}

TEST_F(VoiceExchangeTest, MutingActsAtOnceForTheEar) {
    ann_.switch_microphone(true);
    EXPECT_GT(talk(1.0), 0.02F);
    bob_.set_muted({kAnn});
    // What had arrived before plays out.
    EXPECT_EQ(talk(0.3), 0.0F);
}

TEST_F(VoiceExchangeTest, PosesGoTheSameWayAndDoNotNeedTheMicrophone) {
    ann_.poses().show({5, {}}, {{kBob, 2.0F}});
    talk(0.02);
    const auto heard = bob_.poses().take();
    ASSERT_EQ(heard.size(), 1U);
    EXPECT_EQ(heard[0].from, kAnn);
    EXPECT_EQ(heard[0].pose.time_ms(), 5U);
}

TEST_F(VoiceExchangeTest, SoundMayBePlayedWhileEverythingElseChanges) {
    std::atomic<bool> is_done{false};
    std::thread speaker{[&] {
        std::vector<float> out(512);
        while (!is_done) {
            for (std::size_t seat = 0; seat < Conversation::kSeats; ++seat) {
                bob_.play(seat, out, std::chrono::steady_clock::now());
            }
        }
    }};
    ann_.switch_microphone(true);
    const auto sound = Voice::speech(0.02);
    for (int i = 0; i < 2'000; ++i) {
        ann_.microphone().write(sound);
        const auto now = std::chrono::steady_clock::now();
        ann_.step(now);
        bob_.step(now);
        if (i % 50 == 0) {
            bob_.set_neighbours(i % 100 == 0 ? std::vector<net::Neighbour>{} : only(kAnn));
            static_cast<void>(bob_.conversation().loudness_of(kAnn));
        }
    }
    is_done = true;
    speaker.join();
}

}  // namespace
}  // namespace vw::voice
