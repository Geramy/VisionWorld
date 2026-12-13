#include <VWServer/Interest/AvatarUpdates.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

#include <map>
#include <optional>
#include <vector>

namespace vw::server {
namespace {

using packets::VWAvatarsPacket;

/// One player in the middle hears about another, who stands and walks.
class StandingStillTest : public testing::Test {
protected:
    struct Told {
        std::uint32_t tick;
        wire::AvatarState avatar;
    };

    StandingStillTest() {
        sessions_.join(PeerId{1}, "viewer", rules_.spawn, {});
        sessions_.join(PeerId{2}, "other", at(5.0F), {});
    }

    [[nodiscard]] wire::WorldPosition at(float x) const { return moved_by(rules_.spawn, {x, 0, 0}); }

    /// Every headset sends a move in each tick, also when nothing changed.
    void step(float x, float yaw = 0.0F, float speed = 0.0F) {
        ++tick_;
        auto& other = *sessions_.find(PeerId{2});
        other.accept({tick_, 0, at(x), {speed, 0, 0}, yaw}, {}, 0.0F);
        sessions_.has_moved(other);
        updates_.send_all(sessions_, tick_, [&](PeerId viewer, const VWAvatarsPacket& packet) {
            for (const auto& avatar : packet.avatars()) {
                if (viewer == PeerId{1} && avatar.player_id() != packet.avatars().front().player_id()) {
                    told_.push_back({tick_, avatar});
                }
                own_ += viewer == PeerId{2} && avatar.player_id() == static_cast<std::uint64_t>(other.player());
            }
        });
    }
    void stand(int ticks, float x, float yaw = 0.0F) {
        for (int i = 0; i < ticks; ++i) {
            step(x, yaw);
        }
    }
    std::vector<Told> take() { return std::exchange(told_, {}); }
    [[nodiscard]] float east(const wire::AvatarState& avatar) const {
        return offset_between(rules_.spawn, avatar.position()).x();
    }

    WorldRules rules_;
    SessionTable sessions_;
    AvatarUpdates updates_{rules_};
    std::uint32_t tick_ = 100;
    std::vector<Told> told_;
    int own_ = 0;
};

TEST_F(StandingStillTest, WhoeverStandsIsNamedSeldomButWithinThePromise) {
    stand(30, 5.0F);
    EXPECT_GE(take().size(), Stillness::kTicksToSettle) << "first often, as datagrams get lost";
    stand(300, 5.0F);
    const auto told = take();
    EXPECT_LE(told.size(), 31U);
    EXPECT_GE(told.size(), 300 / VWAvatarsPacket::kForgetAfterTicks * 5)
        << "an app that loses four in a row still knows them";
    for (std::size_t i = 1; i < told.size(); ++i) {
        EXPECT_LE(told[i].tick - told[i - 1].tick, VWAvatarsPacket::kMaxTicksBetweenUpdates);
    }
    EXPECT_EQ(own_, 330) << "about oneself one hears in every tick";
}

TEST_F(StandingStillTest, WhoeverStartsIsHeardAtOnceFromWhereTheyStood) {
    stand(100, 5.0F);
    take();
    for (int i = 1; i <= 10; ++i) {
        step(5.0F + 0.05F * static_cast<float>(i), 0.0F, 1.5F);
    }
    const auto told = take();
    ASSERT_EQ(told.size(), 10U);
    EXPECT_EQ(told.front().tick, tick_ - 9) << "in the tick in which they start";
    EXPECT_NEAR(east(told[0].avatar), 5.0F, 0.001F);
    EXPECT_EQ(told[0].avatar.velocity().x(), 0.0F);
    EXPECT_NEAR(east(told[1].avatar), 5.1F, 0.001F);
    EXPECT_NEAR(east(told[9].avatar), 5.5F, 0.001F);
}

TEST_F(StandingStillTest, TheLastWordIsWhereTheyStopped) {
    for (int i = 0; i < 10; ++i) {
        step(5.0F + 0.05F * static_cast<float>(i), 0.0F, 1.5F);
    }
    stand(200, 5.47F);
    const auto told = take();
    EXPECT_NEAR(east(told.back().avatar), 5.47F, 0.001F);
    EXPECT_EQ(told.back().avatar.velocity().x(), 0.0F);
}

TEST_F(StandingStillTest, SwayingAndCreepingNeverLeadsFarOff) {
    auto x = 5.0F;
    std::optional<wire::AvatarState> known;
    for (int i = 0; i < 2'000; ++i) {
        x += i % 2 == 0 ? 0.0007F : -0.0003F;
        step(x, 0.0002F * static_cast<float>(i));
        for (const auto& told : take()) {
            known = told.avatar;
        }
        ASSERT_TRUE(known);
        // What is told in the tick of a start is the place before, for that one tick.
        EXPECT_NEAR(east(*known), x, Stillness::kMetres + 0.001F) << i;
        EXPECT_NEAR(known->yaw(), 0.0002F * static_cast<float>(i), Stillness::kRadians + 0.001F) << i;
    }
}

TEST_F(StandingStillTest, ATurnCountsAsMoving) {
    stand(100, 5.0F);
    take();
    for (int i = 1; i <= 10; ++i) {
        step(5.0F, 0.1F * static_cast<float>(i));
    }
    const auto told = take();
    EXPECT_EQ(told.size(), 10U);
    EXPECT_NEAR(told.back().avatar.yaw(), 1.0F, 0.001F);
}

TEST_F(StandingStillTest, WhoeverIsPutElsewhereIsNotSaidToStillBeThere) {
    stand(100, 5.0F);
    take();
    step(60.0F);
    const auto told = take();
    ASSERT_EQ(told.size(), 1U);
    EXPECT_NEAR(east(told.front().avatar), 60.0F, 0.01F);
}

TEST_F(StandingStillTest, ANewcomerHearsOfThoseWhoStandAtOnce) {
    stand(100, 5.0F);
    sessions_.leave(PeerId{1});
    sessions_.join(PeerId{1}, "viewer again", rules_.spawn, {});
    take();
    step(5.0F);
    EXPECT_EQ(take().size(), 1U);
}

TEST_F(StandingStillTest, TheNextOneInTheSlotIsSomebodyElse) {
    stand(100, 5.0F);
    sessions_.leave(PeerId{2});
    sessions_.join(PeerId{2}, "new", at(-3.0F), {});
    take();
    step(-3.0F);
    const auto told = take();
    ASSERT_EQ(told.size(), 1U);
    EXPECT_NEAR(east(told.front().avatar), -3.0F, 0.001F);
}

}  // namespace
}  // namespace vw::server
