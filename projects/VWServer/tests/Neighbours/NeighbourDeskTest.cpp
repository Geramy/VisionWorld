#include "../Ownership/LandTown.hpp"

#include <VWServer/Neighbours/NeighbourDesk.hpp>

namespace vw::server {
namespace {

/// Ann and Bob stand together, Cat is far away.
class NeighbourDeskTest : public LandTown {
protected:
    void SetUp() override {
        LandTown::SetUp();
        for (const auto peer : {kAnn, kBob, kCat}) {
            ASSERT_TRUE(enter(peer));
        }
        stand(kCat, moved_by(kSpawn, {100, 0, 0}));
        talk();
        wish(kCat, {});
        look();
    }

    void look() {
        now_ += std::chrono::seconds{1};
        neighbours_.step(transport_, sessions_, desk_->books().people, now_);
    }

    /// Switches both microphones on.
    void talk() {
        for (const auto peer : {kAnn, kBob}) {
            wish(peer, {.is_microphone_on = true, .takes_voices = true, .muted = {}});
        }
    }
    void wish(PeerId peer, const packets::VWVoiceStatePacket::State& state) {
        neighbours_.hear(*sessions_.find(peer), packets::VWVoiceStatePacket{state});
    }
    /// Whether one voice gets from Ann to Bob.
    bool is_heard() {
        const auto before = heard(kBob).passed_on.size();
        pass_on(kAnn, kBob);
        return heard(kBob).passed_on.size() > before;
    }

    void pass_on(PeerId from, PeerId to, std::size_t count = 1) {
        for (std::size_t i = 0; i < count; ++i) {
            neighbours_.pass_on(transport_, *sessions_.find(from),
                                packets::VWPassOnPacket{player(to), kVoice}, now_);
        }
    }

    [[nodiscard]] PlayerId player(PeerId peer) { return sessions_.find(peer)->player(); }
    [[nodiscard]] const std::vector<PlayerId>& neighbours(PeerId peer) {
        return heard(peer).neighbours;
    }

    const ByteBuffer kVoice = ByteBuffer(10, static_cast<std::byte>(packets::PacketId::Voice));
    NeighbourDesk neighbours_{WorldRules{}};
};

TEST_F(NeighbourDeskTest, EveryoneHearsOfTheirNeighboursOnceForEachChange) {
    EXPECT_EQ(neighbours(kAnn), std::vector{player(kBob)});
    EXPECT_EQ(neighbours(kBob), std::vector{player(kAnn)});
    EXPECT_EQ(heard(kCat).neighbour_packets, 0U) << "nobody is there, and that is no news";
    look();
    EXPECT_EQ(heard(kAnn).neighbour_packets, 1U);

    stand(kCat, kSpawn);
    look();
    EXPECT_EQ(neighbours(kAnn), (std::vector{player(kBob), player(kCat)}));
    stand(kAnn, moved_by(kSpawn, {100, 0, 0}));
    look();
    EXPECT_TRUE(neighbours(kAnn).empty());
    EXPECT_EQ(neighbours(kBob), std::vector{player(kCat)});
}

TEST_F(NeighbourDeskTest, ABlockEndsIt) {
    ASSERT_FALSE(ask(kAnn, land::BlockPerson{person(kBob), "Bob"}).refusal());
    look();
    EXPECT_TRUE(neighbours(kAnn).empty());
    EXPECT_TRUE(neighbours(kBob).empty());
    pass_on(kAnn, kBob);
    EXPECT_TRUE(heard(kBob).passed_on.empty());
}

TEST_F(NeighbourDeskTest, PassesOnWithTheNameOfTheSender) {
    pass_on(kAnn, kBob);
    ASSERT_EQ(heard(kBob).passed_on.size(), 1U);
    EXPECT_EQ(heard(kBob).passed_on[0].player(), player(kAnn));
    EXPECT_EQ(heard(kBob).passed_on[0].frame(), kVoice);
    pass_on(kAnn, kCat);
    EXPECT_TRUE(heard(kCat).passed_on.empty()) << "they are no neighbours";
}

TEST_F(NeighbourDeskTest, VoicesOnlyGoToThoseWhoWantThem) {
    EXPECT_TRUE(is_heard());
    wish(kBob, {.is_microphone_on = true, .takes_voices = true, .muted = {player(kAnn)}});
    EXPECT_FALSE(is_heard()) << "Bob muted Ann";
    wish(kBob, {.is_microphone_on = true, .takes_voices = false, .muted = {}});
    EXPECT_FALSE(is_heard());
    talk();
    wish(kAnn, {.is_microphone_on = false, .takes_voices = true, .muted = {}});
    EXPECT_FALSE(is_heard()) << "Ann's microphone is off, whatever her device sends";
}

TEST_F(NeighbourDeskTest, NoVoiceGoesToSomebodyWhoSaidNothingAboutVoices) {
    neighbours_ = NeighbourDesk{WorldRules{}};
    const auto before = heard(kBob).neighbour_packets;
    wish(kAnn, {.is_microphone_on = true, .takes_voices = true, .muted = {}});
    look();
    EXPECT_FALSE(is_heard());
    EXPECT_EQ(heard(kBob).neighbour_packets, before) << "an older app does not know the packet";
    wish(kBob, {.is_microphone_on = false, .takes_voices = true, .muted = {}});
    look();
    EXPECT_TRUE(is_heard());
}

TEST_F(NeighbourDeskTest, VoicesNeverGoWhereSomebodyCouldListen) {
    for (const auto peer : {kAnn, kBob}) {
        transport_.overheard = {peer};
        EXPECT_FALSE(is_heard());
    }
    transport_.overheard.clear();
    EXPECT_TRUE(is_heard());
}

TEST_F(NeighbourDeskTest, PassesOnNoMoreThanVoicesNeed) {
    pass_on(kAnn, kBob, 5'000);
    const auto first = heard(kBob).passed_on.size();
    EXPECT_GE(first, 8U * 50U);
    EXPECT_LT(first, 700U);
    now_ += std::chrono::seconds{1};
    pass_on(kAnn, kBob);
    EXPECT_EQ(heard(kBob).passed_on.size(), first + 1);
}

TEST_F(NeighbourDeskTest, WhoeverLeavesIsNoNeighbourAnyMore) {
    sessions_.leave(kBob);
    neighbours_.left(kBob);
    pass_on(kAnn, kAnn);
    look();
    EXPECT_TRUE(neighbours(kAnn).empty());
    EXPECT_TRUE(heard(kAnn).passed_on.empty());
}

TEST_F(NeighbourDeskTest, AWorldCanLeaveItToTheNetwork) {
    WorldRules rules;
    rules.passes_on_for_neighbours = false;
    neighbours_ = NeighbourDesk{rules};
    talk();
    look();
    EXPECT_EQ(neighbours(kAnn), std::vector{player(kBob)});
    EXPECT_FALSE(is_heard());
}

}  // namespace
}  // namespace vw::server
