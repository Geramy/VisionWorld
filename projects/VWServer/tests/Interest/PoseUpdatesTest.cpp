#include <VWServer/Interest/PoseUpdates.hpp>

#include <VWServer/World/SessionTable.hpp>
#include <VWServer/World/WorldRules.hpp>
#include <VWShared/Avatar/CoarsePoseWire.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

#include <map>
#include <set>
#include <utility>

namespace vw::server {
namespace {

class PoseUpdatesTest : public testing::Test {
protected:
    PlayerSession& join(std::uint64_t peer, float x) {
        auto& session = sessions_.join(PeerId{peer}, "p", moved_by(rules_.spawn, {x, 0, 0}), {});
        session.set_person(PersonId{peer});
        return session;
    }

    void hold(std::uint64_t peer) {
        updates_.hear(*sessions_.find(PeerId{peer}), {.yaw = 0.0F, .eyes = {0.0F, 1.6F, 0.1F}}, tick_);
    }

    void move(std::uint64_t peer, float x) {
        auto& session = *sessions_.find(PeerId{peer});
        session.accept({tick_, 0, moved_by(rules_.spawn, {x, 0, 0}), {}, 0.0F}, {}, 0.0F);
    }

    /// One tick, in which all of `speakers` tell how they hold themselves.
    void step(const std::set<std::uint64_t>& speakers) {
        for (const auto peer : speakers) {
            hold(peer);
        }
        ++tick_;
        grid_.rebuild(sessions_);
        updates_.send_all(grid_, tick_, people_, [this](PeerId viewer, const packets::VWPosesPacket& packet) {
            EXPECT_EQ(packet.server_tick(), tick_);
            EXPECT_FALSE(packet.poses().empty());
            EXPECT_LE(packet.poses().size(), PoseUpdates::kMaxPerTick);
            for (const auto& pose : packet.poses()) {
                ++heard_[{static_cast<std::uint64_t>(viewer), pose.player_id()}];
                oldest_ = std::max(oldest_, avatar::CoarsePoseWire::age_of(pose));
            }
        });
    }

    [[nodiscard]] int heard(std::uint64_t viewer, std::uint64_t speaker) {
        return heard_[{viewer, static_cast<std::uint64_t>(sessions_.find(PeerId{speaker})->player())}];
    }

    WorldRules rules_;
    SessionTable sessions_;
    InterestGrid grid_{rules_.view_distance_metres};
    land::People people_;
    PoseUpdates updates_;
    std::uint32_t tick_ = 100;
    std::map<std::pair<std::uint64_t, std::uint64_t>, int> heard_;
    std::uint32_t oldest_ = 0;
};

TEST_F(PoseUpdatesTest, NearPeopleLearnMoreOftenAndFarOnesNothing) {
    join(1, 0.0F);
    join(2, 5.0F);
    join(3, 35.0F);
    join(4, 60.0F);
    for (int i = 0; i < 30; ++i) {
        step({1});
    }
    EXPECT_EQ(heard(2, 1), 10);
    EXPECT_EQ(heard(3, 1), 3);
    EXPECT_EQ(heard(4, 1), 0);
    EXPECT_EQ(heard(1, 1), 0);
}

TEST_F(PoseUpdatesTest, NobodyHearsTheSameTwice) {
    join(1, 0.0F);
    join(2, 5.0F);
    step({1});
    for (int i = 0; i < 100; ++i) {
        step({});
    }
    EXPECT_EQ(heard(2, 1), 1);
}

TEST_F(PoseUpdatesTest, BlockedPeopleLearnNothingOfEachOther) {
    join(1, 0.0F);
    join(2, 2.0F);
    join(3, 4.0F);
    land::PeopleChanges changes;
    changes.blocks.put.push_back({.who = {.by = PersonId{1}, .whom = PersonId{2}}, .name = ""});
    people_.apply(changes);
    for (int i = 0; i < 30; ++i) {
        step({1, 2, 3});
    }
    EXPECT_EQ(heard(1, 2), 0);
    EXPECT_EQ(heard(2, 1), 0);
    EXPECT_EQ(heard(1, 3), 10);
    EXPECT_EQ(heard(3, 2), 10);
}

TEST_F(PoseUpdatesTest, EverybodyInACrowdGetsTheirTurn) {
    std::set<std::uint64_t> all;
    for (std::uint64_t peer = 1; peer <= 60; ++peer) {
        join(peer, 0.1F * static_cast<float>(peer));
        all.insert(peer);
    }
    for (int i = 0; i < 60; ++i) {
        step(all);
    }
    for (std::uint64_t speaker = 2; speaker <= 60; ++speaker) {
        EXPECT_GE(heard(1, speaker), 10) << speaker;
    }
}

TEST_F(PoseUpdatesTest, WhoeverSpeaksAgainAfterALongSilenceIsHeardAtOnce) {
    join(1, 0.0F);
    join(2, 5.0F);
    step({1});
    for (int i = 0; i < 200; ++i) {
        step({});
    }
    ASSERT_EQ(heard(2, 1), 1);
    step({1});
    EXPECT_EQ(heard(2, 1), 2);
}

TEST_F(PoseUpdatesTest, WhoeverComesNearIsHeard) {
    join(1, 300.0F);
    join(2, 0.0F);
    for (int i = 0; i < 10; ++i) {
        step({1});
    }
    EXPECT_EQ(heard(2, 1), 0);
    move(1, 3.0F);
    step({1});
    EXPECT_EQ(heard(2, 1), 1) << "they jumped here";
    move(1, 300.0F);
    for (int i = 0; i < 10; ++i) {
        step({1});
    }
    EXPECT_EQ(heard(2, 1), 1) << "and away";
    move(2, 298.0F);
    step({1});
    EXPECT_EQ(heard(2, 1), 2) << "and the other after them";
}

TEST_F(PoseUpdatesTest, ABlockCountsFromTheNextTickAndEndsSoon) {
    join(1, 0.0F);
    join(2, 2.0F);
    step({1});
    ASSERT_EQ(heard(2, 1), 1);
    const land::BlockKey key{.by = PersonId{2}, .whom = PersonId{1}};
    land::PeopleChanges changes;
    changes.blocks.put.push_back({.who = key, .name = ""});
    people_.apply(changes);
    for (int i = 0; i < 20; ++i) {
        step({1});
    }
    EXPECT_EQ(heard(2, 1), 1);
    land::PeopleChanges peace;
    peace.blocks.gone.push_back(key);
    people_.apply(peace);
    for (int i = 0; i < 11; ++i) {
        step({1});
    }
    EXPECT_GE(heard(2, 1), 2);
}

TEST_F(PoseUpdatesTest, WhoeverTakesAPlaceDoesNotInheritAPose) {
    join(1, 0.0F);
    join(2, 2.0F);
    hold(1);
    sessions_.leave(PeerId{1});
    join(3, 0.0F);
    step({});
    EXPECT_TRUE(heard_.empty());
}

}  // namespace
}  // namespace vw::server
