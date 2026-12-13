#include "../../../VWVoice/tests/Support/Voice.hpp"

#include <VWClientCore/Neighbours/NeighbourErrand.hpp>
#include <VWClientCore/Neighbours/ServedPeerLink.hpp>
#include <VWServer/World/WorldServer.hpp>
#include <VWShared/Net/LoopbackNetwork.hpp>
#include <VWVoice/Exchange/VoiceExchange.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <deque>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace vw::bot {
namespace {

using namespace std::chrono_literals;
using voice::kSampleRate;
using voice::kStepSamples;
using voice::Voice;

/// Somebody without a headset who hums a note of their own into the microphone.
class Hummer {
public:
    Hummer(net::LoopbackNetwork& network, std::uint64_t number, TimePoint now)
        : transport_(network.attach(PeerId{number})),
          client_(transport_, PeerId{1000}),
          pitch_(200.0 + 17.0 * static_cast<double>(number)),
          note_(Voice::speech(10.0, pitch_)),
          now_(now) {
        client_.join("Hummer " + std::to_string(number));
    }

    void switch_microphone(bool is_on) {
        link_->is_microphone_on = is_on;
        exchange_.switch_microphone(is_on);
    }

    void walk(float x, TimePoint now) {
        const auto seconds = std::chrono::duration<float>(now - now_).count();
        now_ = now;
        client_.move_by({x, 0, 0}, seconds, ++moves_ * 20);
    }

    /// 20 ms. The sound of the room is always there, also while the microphone is off.
    void live(TimePoint now) {
        client_.receive(now);
        errand_.run(client_);
        if (const auto* players = link_->neighbours.take()) {
            std::vector<net::Neighbour> neighbours;
            for (const auto player : *players) {
                neighbours.push_back({.player = player, .endpoint = {}, .local_endpoints = {}});
            }
            exchange_.set_neighbours(std::move(neighbours));
        }
        if (const auto* muted = link_->muted.take()) {
            exchange_.set_muted(*muted);
        }
        exchange_.microphone().write(std::span{note_}.subspan(sung_, kStepSamples));
        sung_ = (sung_ + kStepSamples) % (note_.size() - kStepSamples);
        exchange_.step(now);
        voice::StepSound sum{};
        for (std::size_t seat = 0; seat < voice::Conversation::kSeats; ++seat) {
            voice::StepSound one;
            exchange_.play(seat, one, now);
            std::ranges::transform(sum, one, sum.begin(), std::plus{});
        }
        heard_.insert(heard_.end(), sum.begin(), sum.end());
    }

    /// Whether the last half second had that person's note in it.
    [[nodiscard]] bool hears(const Hummer& other) const {
        return Voice::tone(std::span{heard_}.last(kSampleRate / 2), other.pitch_) > 0.04F;
    }
    [[nodiscard]] bool is_joined() const { return client_.is_joined(); }

private:
    net::LoopbackTransport transport_;
    client::WorldClient<net::LoopbackTransport> client_;
    std::shared_ptr<client::NeighbourLink> link_ = std::make_shared<client::NeighbourLink>();
    client::ChatLink chat_;
    client::NeighbourErrand errand_{*link_, chat_};
    voice::VoiceExchange<client::ServedPeerLink> exchange_{client::ServedPeerLink{link_}};
    double pitch_;
    std::vector<float> note_;
    std::size_t sung_ = 0;
    std::uint32_t moves_ = 0;
    TimePoint now_;
    std::vector<float> heard_;
};

/// A real server and three people, in simulated time.
class VoiceStoryTest : public testing::Test {
protected:
    VoiceStoryTest() {
        for (std::uint64_t number = 1; number <= 3; ++number) {
            people_.emplace_back(network_, number, now_);
        }
        live(1s);
    }

    void live(std::chrono::milliseconds time) {
        for (const auto ends_at = now_ + time; now_ < ends_at; now_ += 20ms) {
            world_.land().generator().finish();
            world_.step(now_);
            for (auto& person : people_) {
                person.live(now_);
            }
        }
    }

    net::LoopbackNetwork network_;
    net::LoopbackTransport transport_ = network_.attach(PeerId{1000});
    static server::WorldRules rules() {
        server::WorldRules rules;
        // They walk straight on over hills and valleys.
        rules.checks_height = false;
        return rules;
    }

    server::WorldServer<net::LoopbackTransport> world_{transport_, rules()};
    TimePoint now_ = TimePoint{} + 1h;
    std::deque<Hummer> people_;
};

TEST_F(VoiceStoryTest, PeopleHearEachOtherOnlyWithTheMicrophoneOn) {
    auto& ann = people_[0];
    auto& bob = people_[1];
    auto& cat = people_[2];
    ASSERT_TRUE(ann.is_joined() && bob.is_joined() && cat.is_joined());
    EXPECT_FALSE(bob.hears(ann));

    ann.switch_microphone(true);
    live(1'500ms);
    EXPECT_TRUE(bob.hears(ann));
    EXPECT_TRUE(cat.hears(ann));
    EXPECT_FALSE(ann.hears(bob)) << "Bob's microphone is off";
    EXPECT_FALSE(ann.hears(ann));

    cat.switch_microphone(true);
    ann.switch_microphone(false);
    live(1'500ms);
    EXPECT_FALSE(bob.hears(ann));
    EXPECT_TRUE(bob.hears(cat));
    EXPECT_TRUE(ann.hears(cat));
}

TEST_F(VoiceStoryTest, VoicesEndFarAway) {
    auto& ann = people_[0];
    auto& bob = people_[1];
    auto& cat = people_[2];
    ann.switch_microphone(true);
    for (int step = 0; step < 100; ++step) {
        bob.walk(0.7F, now_);
        live(20ms);
    }
    live(1'500ms);
    EXPECT_FALSE(bob.hears(ann));
    EXPECT_TRUE(cat.hears(ann));
}

TEST_F(VoiceStoryTest, WhoeverWalksAwaySlowlyStaysLinkedForAWhile) {
    auto& ann = people_[0];
    auto& bob = people_[1];
    ann.switch_microphone(true);
    live(500ms);
    // Further than a new pair may be apart, and not as far as a linked one.
    for (int step = 0; step < 1'600; ++step) {
        bob.walk(0.03F, now_);
        live(20ms);
    }
    EXPECT_TRUE(bob.hears(ann));
}

}  // namespace
}  // namespace vw::bot
