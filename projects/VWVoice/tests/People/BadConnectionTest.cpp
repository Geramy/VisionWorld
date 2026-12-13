#include "../Support/Voice.hpp"

#include <VWVoice/People/Speaker.hpp>
#include <VWVoice/People/Talker.hpp>

#include <gtest/gtest.h>

#include <map>
#include <random>

namespace vw::voice {
namespace {

using std::chrono::milliseconds;

struct Connection {
    double loss = 0.0;
    /// Each packet takes a random time in between.
    milliseconds fastest{20};
    milliseconds slowest{20};
};

struct Heard {
    std::vector<float> sound;
    PlayoutTally tally;
    /// From the mouth to the ear, without microphone and speaker.
    milliseconds delay{0};
};

/// The delay at which what was heard fits best to the loudness of what was said.
milliseconds delay_between(const std::vector<float>& said, const std::vector<float>& heard) {
    constexpr std::size_t kPart = kSampleRate / 1'000 * 5;
    const auto loudness = [](const std::vector<float>& sound) {
        std::vector<double> parts;
        for (std::size_t at = 0; at + kPart <= sound.size(); at += kPart) {
            parts.push_back(Voice::loudness(std::span{sound}.subspan(at, kPart)));
        }
        return parts;
    };
    const auto spoken = loudness(said);
    const auto played = loudness(heard);
    double least = 1e9;
    std::size_t best = 0;
    // One syllable takes 250 ms, so longer delays would look like shorter ones.
    for (std::size_t delay = 0; delay < 49; ++delay) {
        double difference = 0.0;
        for (std::size_t i = spoken.size() / 2; i + delay < played.size(); ++i) {
            difference += std::abs(spoken[i] - played[i + delay]);
        }
        if (difference < least) {
            least = difference;
            best = delay;
        }
    }
    return milliseconds{5 * best};
}

Heard talk_over(const Connection& connection, double seconds) {
    constexpr std::size_t kBlock = 512;
    std::mt19937 random{3};
    std::uniform_real_distribution<double> share{0.0, 1.0};
    Talker talker{1};
    Speaker speaker;
    const auto said = Voice::speech(seconds);
    std::multimap<TimePoint, packets::VWVoicePacket> under_way;
    Heard heard{.sound = std::vector<float>(said.size()), .tally = {}};

    const auto start = TimePoint{} + std::chrono::hours{1};
    for (std::size_t at = 0; at + kBlock <= said.size(); at += kBlock) {
        const auto now = start + std::chrono::nanoseconds{(at + kBlock) * 1'000'000'000 / kSampleRate};
        talker.add(std::span{said}.subspan(at, kBlock), [&](const auto& packet) {
            if (share(random) >= connection.loss) {
                const auto span = connection.slowest - connection.fastest;
                under_way.emplace(now + connection.fastest +
                                      std::chrono::duration_cast<Duration>(span * share(random)),
                                  packet);
            }
        });
        while (!under_way.empty() && under_way.begin()->first <= now) {
            speaker.hear(under_way.begin()->second, now);
            under_way.erase(under_way.begin());
        }
        speaker.play(std::span{heard.sound}.subspan(at, kBlock), now);
    }
    heard.tally = speaker.tally();
    heard.delay = delay_between(said, heard.sound);
    const auto& tally = heard.tally;
    std::cout << "loss " << connection.loss * 100 << " %, " << connection.fastest.count() << " to "
              << connection.slowest.count() << " ms: delay " << heard.delay.count() << " ms, played "
              << tally.played << ", recovered " << tally.recovered << ", concealed "
              << tally.concealed << ", useless " << tally.useless << ", merged " << tally.merged
              << '\n';
    return heard;
}

double share_of_gaps(const PlayoutTally& tally) {
    return static_cast<double>(tally.concealed) /
           static_cast<double>(tally.played + tally.recovered + tally.concealed);
}

TEST(BadConnectionTest, AGoodOneIsHeardAtOnceAndWhole) {
    const auto heard = talk_over({}, 20.0);
    EXPECT_EQ(heard.tally.concealed + heard.tally.recovered + heard.tally.useless, 0U);
    EXPECT_LE(heard.delay, milliseconds{100});
    EXPECT_NEAR(Voice::loudness(std::span{heard.sound}.subspan(kSampleRate)),
                Voice::loudness(Voice::speech(1.0)), 0.02F);
}

TEST(BadConnectionTest, LossIsMostlyMadeUpFor) {
    const auto heard = talk_over({.loss = 0.05}, 60.0);
    EXPECT_GT(heard.tally.recovered, 100U);
    EXPECT_LT(share_of_gaps(heard.tally), 0.01);
    EXPECT_LE(heard.delay, milliseconds{120});
}

TEST(BadConnectionTest, UnevenAndDisorderedPacketsLoseFewWords) {
    const auto heard = talk_over({.fastest = milliseconds{20}, .slowest = milliseconds{100}}, 60.0);
    EXPECT_LT(share_of_gaps(heard.tally), 0.01);
    EXPECT_LE(heard.delay, milliseconds{200});
}

TEST(BadConnectionTest, EverythingAtOnceStaysUnderstandable) {
    const auto heard = talk_over(
        {.loss = 0.1, .fastest = milliseconds{30}, .slowest = milliseconds{90}}, 60.0);
    EXPECT_LT(share_of_gaps(heard.tally), 0.04);
    EXPECT_LE(heard.delay, milliseconds{220});
}

}  // namespace
}  // namespace vw::voice
