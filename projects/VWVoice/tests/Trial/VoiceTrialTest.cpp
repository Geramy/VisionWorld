#include "../Support/Voice.hpp"

#include <VWVoice/Exchange/VoiceExchange.hpp>
#include <VWVoice/Trial/VoiceTrial.hpp>

#include <gtest/gtest.h>

#include <map>
#include <string>

namespace vw::voice {
namespace {

/// A headset whose loudspeaker the microphone hears.
class VoiceTrialTest : public testing::Test {
protected:
    static constexpr float kEcho = 0.1F;

    VoiceTrialTest() {
        exchange_.set_neighbours(
            {{.player = TrialPartner::kPartner, .endpoint = {}, .local_endpoints = {}}});
        exchange_.switch_microphone(true);
    }

    static std::array<std::vector<float>, kTrialParts.size()> sentences() {
        std::array<std::vector<float>, kTrialParts.size()> result;
        for (std::size_t i = 0; i < result.size(); ++i) {
            if (!kTrialParts[i].words.empty()) {
                result[i] = Voice::speech(3.0, 200.0);
            }
        }
        return result;
    }

    /// Runs the whole minute. The player says one second of a tone at the given height once
    /// it is their turn.
    void run(double own_pitch) {
        const auto words = Voice::speech(1.0, own_pitch);
        std::size_t spoken = 0;
        StepSound heard{};
        while (!trial_.is_over()) {
            const auto& part = trial_.part();
            StepSound sound{};
            if (!part.cancels_echo) {
                for (std::size_t i = 0; i < sound.size(); ++i) {
                    sound[i] = kEcho * heard[i];
                }
            }
            ++steps_[std::string{part.name}];
            const auto is_players_turn = part.repeats && steps_["repeating"] > 4 * 50;
            if (is_players_turn && spoken < words.size()) {
                std::copy_n(words.begin() + static_cast<std::ptrdiff_t>(spoken), kStepSamples,
                            sound.begin());
                spoken += kStepSamples;
                said_at_ = now_;
            }
            exchange_.microphone().write(sound);
            now_ += kStep;
            exchange_.step(now_);
            trial_.step(now_, exchange_.microphone_loudness(), exchange_.packets_spoken());
            exchange_.play(0, heard, now_);
            if (part.repeats && said_at_ && Voice::tone(heard, own_pitch) > 0.03F) {
                repeated_at_ = now_;
            }
        }
    }

    std::shared_ptr<net::PeerStreet> street_ = std::make_shared<net::PeerStreet>();
    VoiceExchange<net::LoopbackPeerLink> exchange_{
        net::LoopbackPeerLink{TrialPartner::kPlayer, street_}};
    VoiceTrial trial_{street_, sentences()};
    TimePoint now_ = TimePoint{} + std::chrono::hours{1};
    std::map<std::string, int> steps_;
    std::optional<TimePoint> said_at_;
    std::optional<TimePoint> repeated_at_;
};

TEST_F(VoiceTrialTest, MeasuresTheEchoAndRepeatsWhatIsSaid) {
    run(310.0);
    const auto& bare = trial_.figures(1);
    const auto& cancelled = trial_.figures(2);
    EXPECT_GT(bare.decibels(), -50.0);
    EXPECT_LT(cancelled.decibels(), -90.0);
    EXPECT_GT(bare.packets, 100U);
    EXPECT_LT(cancelled.packets, 10U);

    ASSERT_TRUE(repeated_at_.has_value()) << "the partner repeats";
    const auto delay = std::chrono::duration<double>(*repeated_at_ - *said_at_).count();
    EXPECT_NEAR(delay, 2.1, 0.2);
    EXPECT_EQ(trial_.in_words().size(), kTrialParts.size());
    // About a minute with words of the usual length.
    EXPECT_NEAR(std::chrono::duration<double>(now_ - TimePoint{} - std::chrono::hours{1}).count(),
                48.0, 1.0);
}

}  // namespace
}  // namespace vw::voice
