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
        std::map<PeerId, std::size_t> bytes;
        updates_.send_all(sessions_, tick_, [&](PeerId viewer, const VWAvatarsPacket& packet) {
            const auto frame = packet.to_frame();
            EXPECT_LE(frame.size(), packets::kMaxUnreliableFrameBytes);
            if (!bytes.contains(viewer)) {
                EXPECT_EQ(packet.avatars().front().player_id(), static_cast<std::uint64_t>(viewer));
            }
            bytes[viewer] += packets::kDatagramTicketBytes + frame.size();
            for (const auto& avatar : packet.avatars()) {
                auto& heard = heard_[{viewer, avatar.player_id()}];
                longest_wait_ = std::max(longest_wait_, tick_ - heard.last);
                heard = {tick_, heard.count + 1};
            }
        });
        EXPECT_EQ(bytes.size(), sessions_.size());
        for (const auto& [viewer, size] : bytes) {
            EXPECT_LE(size, rules_.avatar_bytes_per_tick);
        }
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

TEST_F(AvatarUpdatesTest, CountsWhatFitsTheBudget) {
    EXPECT_EQ(AvatarUpdates::avatars_within(0), 1U);
    EXPECT_EQ(AvatarUpdates::avatars_within(packets::kMaxDatagramBytes), VWAvatarsPacket::kMaxAvatars);
    EXPECT_EQ(AvatarUpdates::avatars_within(rules_.avatar_bytes_per_tick),
              2 * VWAvatarsPacket::kMaxAvatars);
}

}  // namespace
}  // namespace vw::server
