#include <VWServer/Presence/Doorkeeper.hpp>

#include <gtest/gtest.h>

namespace vw::server {
namespace {

using namespace std::chrono_literals;
using Peers = std::vector<PeerId>;

const WorldRules kRules{
    .max_players = 3, .max_guests = 2, .hello_timeout = 5s, .connections_per_device = 2};

class DoorkeeperTest : public testing::Test {
protected:
    bool enters(PeerId peer, const std::string& origin) {
        return doorkeeper_.arrived(peer, origin).empty() && doorkeeper_.admits(peer, now_);
    }

    Peers late_after_steps_for(Duration time) {
        constexpr auto kStep = 25ms;
        Peers late;
        for (const auto ends_at = now_ + time; now_ < ends_at;) {
            now_ += kStep;
            late = doorkeeper_.late_guests(now_);
        }
        return late;
    }

    Doorkeeper doorkeeper_{kRules};
    TimePoint now_{1h};
};

TEST_F(DoorkeeperTest, OneDeviceHoldsOnlyAFewConnections) {
    EXPECT_TRUE(enters(PeerId{1}, "a"));
    EXPECT_TRUE(doorkeeper_.arrived(PeerId{2}, "a").empty());
    EXPECT_EQ(doorkeeper_.arrived(PeerId{3}, "a"), Peers{PeerId{3}});
    EXPECT_TRUE(enters(PeerId{4}, "b"));
    doorkeeper_.left(PeerId{3});
    EXPECT_EQ(doorkeeper_.arrived(PeerId{5}, "a"), Peers{PeerId{5}}) << "still two";
    doorkeeper_.left(PeerId{1});
    EXPECT_TRUE(doorkeeper_.arrived(PeerId{6}, "a").empty());
}

TEST_F(DoorkeeperTest, GuestsDoNotTakeThePlacesOfPlayers) {
    EXPECT_TRUE(doorkeeper_.arrived(PeerId{1}, "a").empty());
    EXPECT_TRUE(doorkeeper_.arrived(PeerId{2}, "b").empty());
    EXPECT_EQ(doorkeeper_.arrived(PeerId{3}, "c"), Peers{PeerId{1}}) << "the oldest goes";
    doorkeeper_.left(PeerId{1});
    EXPECT_TRUE(doorkeeper_.admits(PeerId{3}, now_));
}

TEST_F(DoorkeeperTest, GuestsHaveToSayHelloInTime) {
    EXPECT_TRUE(late_after_steps_for(1s).empty());
    EXPECT_TRUE(enters(PeerId{1}, "a"));
    EXPECT_TRUE(doorkeeper_.arrived(PeerId{2}, "b").empty());
    EXPECT_TRUE(late_after_steps_for(5s).empty());
    EXPECT_EQ(late_after_steps_for(100ms), Peers{PeerId{2}});
}

TEST_F(DoorkeeperTest, NobodyIsLateBecauseTheServerHadNoTime) {
    EXPECT_TRUE(late_after_steps_for(1s).empty());
    EXPECT_TRUE(doorkeeper_.arrived(PeerId{1}, "a").empty());
    now_ += 20s;
    EXPECT_TRUE(doorkeeper_.late_guests(now_).empty()) << "the answer to it may just be on its way";
    EXPECT_TRUE(late_after_steps_for(4s).empty());
    EXPECT_EQ(late_after_steps_for(1s), Peers{PeerId{1}});
}

TEST_F(DoorkeeperTest, AFullWorldLetsNobodyInUntilSomeoneLeaves) {
    EXPECT_TRUE(enters(PeerId{1}, "a"));
    EXPECT_TRUE(enters(PeerId{2}, "b"));
    EXPECT_TRUE(enters(PeerId{3}, "c"));
    EXPECT_FALSE(enters(PeerId{4}, "d"));
    doorkeeper_.left(PeerId{4});
    doorkeeper_.left(PeerId{1});
    EXPECT_TRUE(enters(PeerId{5}, "d"));
}

TEST_F(DoorkeeperTest, UnknownDevicesAndAnOpenDoorAreNotLimited) {
    EXPECT_TRUE(enters(PeerId{1}, ""));
    EXPECT_TRUE(enters(PeerId{2}, ""));
    EXPECT_TRUE(enters(PeerId{3}, ""));
    auto open = kRules;
    open.connections_per_device = 0;
    Doorkeeper doorkeeper{open};
    for (std::uint64_t i = 1; i <= 3; ++i) {
        EXPECT_TRUE(doorkeeper.arrived(PeerId{i}, "a").empty());
        EXPECT_TRUE(doorkeeper.admits(PeerId{i}, now_));
    }
}

TEST_F(DoorkeeperTest, ZeroMaxPlayersSetsNoCap) {
    auto open = kRules;
    open.max_players = 0;
    open.connections_per_device = 0;
    EXPECT_EQ(open.max_connections(), 0U);
    Doorkeeper doorkeeper{open};
    for (std::uint64_t i = 1; i <= 10; ++i) {
        EXPECT_TRUE(doorkeeper.arrived(PeerId{i}, "a").empty());
        EXPECT_TRUE(doorkeeper.admits(PeerId{i}, now_));
    }
}

TEST_F(DoorkeeperTest, GuestsSayOnceWhoTheyAre) {
    const PersonKey person{{1, 2, 3}};
    EXPECT_FALSE(doorkeeper_.awaits_proof(PeerId{1})) << "nobody is there";
    EXPECT_TRUE(doorkeeper_.arrived(PeerId{1}, "a").empty());
    EXPECT_TRUE(doorkeeper_.awaits_proof(PeerId{1}));
    EXPECT_FALSE(doorkeeper_.person_of(PeerId{1}));
    doorkeeper_.recognise(PeerId{1}, person);
    EXPECT_FALSE(doorkeeper_.awaits_proof(PeerId{1}));
    EXPECT_TRUE(doorkeeper_.admits(PeerId{1}, now_));
    EXPECT_EQ(doorkeeper_.person_of(PeerId{1}), person);
    doorkeeper_.left(PeerId{1});
    EXPECT_FALSE(doorkeeper_.person_of(PeerId{1}));

    EXPECT_TRUE(enters(PeerId{2}, "a"));
    EXPECT_FALSE(doorkeeper_.awaits_proof(PeerId{2})) << "too late";
}

}  // namespace
}  // namespace vw::server
