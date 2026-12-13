#include "../Support/Voice.hpp"

#include <VWShared/Neighbours/LoopbackPeerLink.hpp>
#include <VWShared/Packets/Core/PacketSets.hpp>
#include <VWVoice/People/Conversation.hpp>
#include <VWVoice/People/Talker.hpp>

#include <gtest/gtest.h>

#include <deque>
#include <vector>

namespace vw::voice {
namespace {

/// Somebody who says one long tone of their own.
class Person {
public:
    Person(std::uint64_t number, std::shared_ptr<net::PeerStreet> street)
        : player_(PlayerId{number}),
          link_(player_, std::move(street)),
          talker_(static_cast<std::uint8_t>(1)),
          tone_(Voice::speech(6.0, pitch())) {}

    [[nodiscard]] PlayerId player() const { return player_; }
    /// So far apart that no overtone of one is a tone of another.
    [[nodiscard]] double pitch() const {
        return 200.0 + 17.0 * static_cast<double>(player_);
    }
    [[nodiscard]] Conversation& conversation() { return conversation_; }

    void meet(const std::vector<PlayerId>& players) {
        std::vector<net::Neighbour> neighbours;
        for (const auto player : players) {
            neighbours.push_back({.player = player, .endpoint = {}, .local_endpoints = {}});
        }
        neighbours_ = players;
        link_.link_with(neighbours);
        conversation_.set_neighbours(neighbours);
    }

    void speak() {
        talker_.add(std::span{tone_}.subspan(said_, kStepSamples), [this](const auto& packet) {
            for (const auto neighbour : neighbours_) {
                link_.send(neighbour, packet);
            }
        });
        said_ += kStepSamples;
    }

    void listen(TimePoint now) {
        link_.poll([&](PlayerId from, ByteView frame) {
            packets::PacketDispatcher<packets::VWVoicePacket>::dispatch(
                packets::Channel::Unreliable, frame,
                [&](const packets::VWVoicePacket& packet) { conversation_.hear(from, packet, now); });
        });
        StepSound sum{};
        for (std::size_t seat = 0; seat < Conversation::kSeats; ++seat) {
            StepSound one;
            conversation_.play(seat, one, now);
            for (std::size_t i = 0; i < one.size(); ++i) {
                sum[i] += one[i];
            }
        }
        heard_.insert(heard_.end(), sum.begin(), sum.end());
    }

    /// Whether the last second had this person's tone in it.
    [[nodiscard]] bool hears(const Person& other) const {
        return Voice::tone(std::span{heard_}.last(kSampleRate), other.pitch()) > 0.04F;
    }

private:
    PlayerId player_;
    net::LoopbackPeerLink link_;
    Talker talker_;
    std::vector<float> tone_;
    std::size_t said_ = 0;
    std::vector<PlayerId> neighbours_;
    Conversation conversation_;
    std::vector<float> heard_;
};

class ConversationTest : public testing::Test {
protected:
    Person& add(std::uint64_t number) { return people_.emplace_back(number, street_); }

    void talk(double seconds) {
        for (int step = 0; step < static_cast<int>(seconds * 50); ++step) {
            for (auto& person : people_) {
                person.speak();
            }
            now_ += kStep;
            for (auto& person : people_) {
                person.listen(now_);
            }
        }
    }

    std::shared_ptr<net::PeerStreet> street_ = std::make_shared<net::PeerStreet>();
    std::deque<Person> people_;
    TimePoint now_ = TimePoint{} + std::chrono::hours{1};
};

TEST_F(ConversationTest, EveryoneHearsTheirNeighboursAndNobodyElse) {
    auto& ann = add(1);
    auto& bob = add(2);
    auto& cat = add(3);
    ann.meet({bob.player()});
    bob.meet({ann.player(), cat.player()});
    cat.meet({bob.player()});
    talk(1.5);
    EXPECT_TRUE(ann.hears(bob));
    EXPECT_FALSE(ann.hears(cat));
    EXPECT_FALSE(ann.hears(ann));
    EXPECT_TRUE(bob.hears(ann));
    EXPECT_TRUE(bob.hears(cat));
    EXPECT_GT(ann.conversation().loudness_of(bob.player()), 0.01F);
    EXPECT_EQ(ann.conversation().loudness_of(cat.player()), 0.0F);
}

TEST_F(ConversationTest, MutedPeopleAreSilentOnlyForThoseWhoMutedThem) {
    auto& ann = add(1);
    auto& bob = add(2);
    auto& cat = add(3);
    ann.meet({bob.player(), cat.player()});
    bob.meet({ann.player(), cat.player()});
    cat.meet({ann.player(), bob.player()});
    ann.conversation().set_muted({cat.player()});
    talk(1.5);
    EXPECT_TRUE(ann.hears(bob));
    EXPECT_FALSE(ann.hears(cat));
    EXPECT_TRUE(bob.hears(cat));

    // Muting lasts, whoever comes and goes.
    ann.meet({bob.player()});
    ann.meet({cat.player()});
    talk(1.5);
    EXPECT_FALSE(ann.hears(cat));
    ann.conversation().set_muted({});
    talk(1.5);
    EXPECT_TRUE(ann.hears(cat));
}

TEST_F(ConversationTest, WhoTakesOverASeatIsHeardWhole) {
    auto& ann = add(1);
    auto& bob = add(2);
    auto& cat = add(3);
    bob.meet({ann.player()});
    cat.meet({ann.player()});
    ann.meet({bob.player()});
    talk(1.5);
    EXPECT_EQ(ann.conversation().at(0), bob.player());
    ann.meet({cat.player()});
    EXPECT_EQ(ann.conversation().at(0), cat.player());
    talk(1.5);
    EXPECT_TRUE(ann.hears(cat));
    EXPECT_FALSE(ann.hears(bob));
    ann.meet({});
    talk(1.5);
    EXPECT_FALSE(ann.hears(cat));
    EXPECT_EQ(ann.conversation().at(0), std::nullopt);
}

}  // namespace
}  // namespace vw::voice
