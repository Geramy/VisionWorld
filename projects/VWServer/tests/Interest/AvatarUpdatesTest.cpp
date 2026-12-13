#include <VWServer/Interest/AvatarUpdates.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

#include <map>
#include <random>
#include <utility>

namespace vw::server {
namespace {

using packets::VWAvatarsPacket;

class AvatarUpdatesTest : public testing::Test {
protected:
    void join(std::uint64_t player, float x, float z = 0.0F) {
        sessions_.join(PeerId{player}, "p", moved_by(rules_.spawn, {x, 0, z}), {});
    }

    /// A crowd spread evenly over a disc.
    void join_crowd(std::uint64_t count, float radius) {
        std::mt19937 random{7};
        std::uniform_real_distribution<float> share{0.0F, 1.0F};
        for (std::uint64_t player = 1; player <= count; ++player) {
            const auto distance = radius * std::sqrt(share(random));
            const auto angle = 6.2831853F * share(random);
            join(player, distance * std::cos(angle), distance * std::sin(angle));
        }
    }

    /// One tick. Checks what every player gets, and notes who hears about whom.
    void step() {
        ++tick_;
        // All turn round, as whoever stands still is named less often; see StandingStillTest.
        for (const auto& [peer, session] : sessions_) {
            sessions_.find(peer)->face(0.1F * static_cast<float>(tick_ % 60));
        }
        std::map<PeerId, std::size_t> bytes;
        updates_.send_all(sessions_, tick_, [&](PeerId viewer, const VWAvatarsPacket& packet) {
            const auto frame = packet.to_frame();
            EXPECT_LE(frame.size(), packets::kMaxUnreliableFrameBytes);
            if (!bytes.contains(viewer)) {
                EXPECT_EQ(packet.avatars().front().player_id(), sessions_.find(viewer)->avatar().player_id());
            }
            bytes[viewer] += packets::kDatagramTicketBytes + frame.size();
            for (const auto& avatar : packet.avatars()) {
                auto& heard = heard_[{viewer, avatar.player_id()}];
                longest_wait_ = std::max(longest_wait_, tick_ - heard.last);
                if (heard.count > 0) {
                    longest_wait_after_first_ = std::max(longest_wait_after_first_, tick_ - heard.last);
                }
                heard = {tick_, heard.count + 1};
            }
        });
        EXPECT_EQ(bytes.size(), sessions_.size());
        for (const auto& [viewer, size] : bytes) {
            EXPECT_LE(size, rules_.avatar_bytes_per_tick);
        }
    }

    void move(std::uint64_t player, float x) {
        auto& session = *sessions_.find(PeerId{player});
        session.accept({tick_, 0, moved_by(rules_.spawn, {x, 0, 0}), {}, 0.0F}, {}, 0.0F);
        sessions_.has_moved(session);
    }

    void run(int ticks) {
        for (int i = 0; i < ticks; ++i) {
            step();
        }
    }

    std::uint32_t times_heard(std::uint64_t viewer, std::uint64_t player) {
        return heard_[{PeerId{viewer}, player}].count;
    }

    struct Heard {
        std::uint32_t last = 0;
        std::uint32_t count = 0;
    };

    WorldRules rules_;
    SessionTable sessions_;
    AvatarUpdates updates_{rules_};
    std::uint32_t tick_ = 0;
    std::uint32_t longest_wait_ = 0;
    std::uint32_t longest_wait_after_first_ = 0;
    std::map<std::pair<PeerId, std::uint64_t>, Heard> heard_;
};

TEST_F(AvatarUpdatesTest, ACrowdOfAHundredIsSeenWholeWithinTheBudget) {
    join_crowd(100, 40.0F);
    run(300);
    EXPECT_EQ(heard_.size(), 100U * 100U);
    EXPECT_LE(longest_wait_, VWAvatarsPacket::kMaxTicksBetweenUpdates);
}

TEST_F(AvatarUpdatesTest, TheFullestViewKeepsThePromise) {
    join_crowd(400, 250.0F);
    for (int i = 0; i < 60; ++i) {
        step();
        // Everyone but the furthest, and the rule holds for those who stay in view.
        const auto longest_ago = std::ranges::min_element(
            heard_, {}, [](const auto& entry) { return entry.second.last; });
        EXPECT_LE(tick_ - longest_ago->second.last, VWAvatarsPacket::kMaxTicksBetweenUpdates);
    }
    std::map<PeerId, std::size_t> seen;
    for (const auto& [pair, heard] : heard_) {
        ++seen[pair.first];
    }
    EXPECT_TRUE(std::ranges::all_of(seen, [](const auto& entry) {
        return entry.second <= VWAvatarsPacket::kMaxInView + 1;
    }));
}

TEST_F(AvatarUpdatesTest, NearPlayersAreHeardEveryTickAndFarOnesLessOften) {
    join(1, 0.0F);
    join(2, 10.0F);
    join(3, 50.0F);
    join(4, 200.0F);
    join(5, 300.0F);
    run(80);
    EXPECT_EQ(times_heard(1, 1), 80U);
    EXPECT_EQ(times_heard(1, 2), 80U);
    EXPECT_EQ(times_heard(1, 3), 20U);
    EXPECT_EQ(times_heard(1, 4), 10U);
    EXPECT_EQ(times_heard(1, 5), 0U);
}

TEST_F(AvatarUpdatesTest, ANewcomerInAnOldSlotHearsAboutEveryoneAtOnce) {
    join(1, 0.0F);
    join(2, 200.0F);
    run(5);
    sessions_.leave(PeerId{1});
    join(3, 0.0F);
    const auto newcomer = sessions_.find(PeerId{3})->avatar().player_id();
    ASSERT_EQ(newcomer, 3U);
    step();
    EXPECT_EQ(times_heard(3, 2), 1U);
}

TEST_F(AvatarUpdatesTest, WhoeverJumpsIsHeardAtOnceFromTheirNewPlace) {
    join(1, 0.0F);
    join(2, 200.0F);
    join(3, 200.0F, 5.0F);
    run(10);
    while (heard_[{PeerId{1}, 2}].last != tick_) {
        step();
    }
    const auto before = times_heard(1, 2);
    move(2, 5.0F);
    step();
    EXPECT_EQ(times_heard(1, 2), before + 1) << "not at the pace of somebody far away";
    run(10);
    EXPECT_EQ(times_heard(1, 2), before + 11) << "and then as often as anybody near";

    const auto far = times_heard(3, 1);
    move(3, -5.0F);
    step();
    EXPECT_EQ(times_heard(3, 1), far + 1) << "the one who jumps hears all there as well";
}

TEST_F(AvatarUpdatesTest, WhoeverComesWalkingIsHeardAndWhoeverGoesIsNot) {
    join(1, 0.0F);
    join(2, 600.0F);
    for (auto x = 600.0F; x > 100.0F; x -= 1.0F) {
        move(2, x);
        step();
        if (x > 256.5F) {
            ASSERT_EQ(times_heard(1, 2), 0U) << x;
        }
    }
    EXPECT_GE(times_heard(1, 2), 15U);
    EXPECT_LE(longest_wait_after_first_, 10U);
    for (auto x = 100.0F; x < 270.0F; x += 1.0F) {
        move(2, x);
        step();
    }
    const auto gone = times_heard(1, 2);
    run(30);
    EXPECT_EQ(times_heard(1, 2), gone);
}

TEST_F(AvatarUpdatesTest, WhoeverLeavesIsNotNamedAgainAndComesBackAsNew) {
    join(1, 0.0F);
    join(2, 3.0F);
    join(3, 4.0F);
    run(3);
    sessions_.leave(PeerId{2});
    run(3);
    EXPECT_EQ(times_heard(1, 2), 3U);
    join(2, 3.0F);
    const auto again = static_cast<std::uint64_t>(sessions_.find(PeerId{2})->player());
    run(3);
    EXPECT_EQ(times_heard(1, again), 3U);
}

TEST_F(AvatarUpdatesTest, ACrowdThatGetsTooLargeAndSmallAgainIsHeardWhole) {
    join_crowd(400, 60.0F);
    run(30);
    for (std::uint64_t player = 101; player <= 400; ++player) {
        sessions_.leave(PeerId{player});
    }
    run(1);
    const auto left_at = tick_;
    run(20);
    for (std::uint64_t other = 2; other <= 100; ++other) {
        EXPECT_GT((heard_[{PeerId{1}, other}].last), left_at) << other;
    }
}

TEST_F(AvatarUpdatesTest, CountsWhatFitsTheBudget) {
    EXPECT_EQ(AvatarUpdates::avatars_within(0), 1U);
    EXPECT_EQ(AvatarUpdates::avatars_within(packets::kMaxDatagramBytes), VWAvatarsPacket::kMaxAvatars);
    EXPECT_EQ(AvatarUpdates::avatars_within(rules_.avatar_bytes_per_tick),
              2 * VWAvatarsPacket::kMaxAvatars);
}

}  // namespace
}  // namespace vw::server
