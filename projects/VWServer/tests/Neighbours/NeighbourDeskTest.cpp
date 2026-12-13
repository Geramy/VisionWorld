#include "NeighbourTown.hpp"

namespace vw::server {
namespace {

using NeighbourDeskTest = NeighbourTown;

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
