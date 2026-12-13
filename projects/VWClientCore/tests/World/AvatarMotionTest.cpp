#include <VWClientCore/World/AvatarMotion.hpp>

#include "Cities.hpp"

#include <VWClientCore/Body/BodyMath.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <numbers>
#include <optional>
#include <string>
#include <utility>

namespace vw::client {
namespace {

constexpr std::uint16_t kTicksPerSecond = 30;
constexpr int kFramesPerTick = 3;
constexpr float kFrameSeconds = 1.0F / (kTicksPerSecond * kFramesPerTick);
constexpr float kMetresPerTick = 0.1F;

/// Near a corner, so walkers cross into another city.
const wire::WorldPosition kOrigin = kCities.place(4, -7, {1023.0F, 0, 1.0F});

class AvatarMotionTest : public testing::Test {
protected:
    /// One player who walks east at a steady 3 m/s.
    void add(std::uint32_t tick, float yaw = 0.0F) {
        const auto east = static_cast<float>(tick - first_tick_) * kMetresPerTick;
        const auto place = moved_by(kOrigin, {east, 0, 0});
        tell(tick, {1, tick, place, {3, 0, 0}, yaw, 1});
    }

    void tell(std::uint32_t tick, const wire::AvatarState& avatar, std::string name = {}) {
        AvatarSnapshot snapshot{.visit = visit_,
                                .server_tick = tick,
                                .tick_rate_hz = kTicksPerSecond,
                                .start = kOrigin,
                                .avatars = {avatar},
                                .names = {std::move(name)},
                                .sightings = {{avatar, tick}}};
        if (heard_) {
            snapshot.avatars.push_back(heard_->avatar);
            snapshot.sightings.push_back(*heard_);
        }
        motion_.add(snapshot, Scene{kOrigin});
    }

    float advance() {
        motion_.advance(kFrameSeconds);
        return motion_.poses().empty() ? NAN : motion_.poses().front().offset.x();
    }

    AvatarMotion motion_;
    /// The last news of another one, who comes along with each tell().
    std::optional<Sighting> heard_;
    std::uint32_t visit_ = 1;
    /// Close to where the counter wraps around.
    std::uint32_t first_tick_ = std::numeric_limits<std::uint32_t>::max() - 50;
};

TEST_F(AvatarMotionTest, KnowsWhatPeopleAreCalled) {
    tell(first_tick_, {1, 0, kOrigin, {}, 0, 1}, "Ada");
    advance();
    ASSERT_EQ(motion_.poses().size(), 1U);
    EXPECT_EQ(motion_.poses().front().name, "Ada");
}

TEST_F(AvatarMotionTest, MovesEvenlyDespiteLostAndLatePictures) {
    auto last = 0.0F;
    for (std::uint32_t tick = 0; tick < 200; ++tick) {
        if (tick % 5 != 0) {
            add(first_tick_ + tick);
        }
        if (tick % 7 == 0) {
            add(first_tick_ + tick - 1);
        }
        for (int frame = 0; frame < kFramesPerTick; ++frame) {
            const auto east = advance();
            if (tick > 30) {
                EXPECT_NEAR(east - last, kMetresPerTick / kFramesPerTick, 0.005F) << tick;
            }
            last = east;
        }
    }
    constexpr auto kUsualDelayTicks = 3;
    EXPECT_NEAR(last, (199 - kUsualDelayTicks) * kMetresPerTick, 0.15F);
    EXPECT_NEAR(motion_.poses().front().metres_per_second, 3.0F, 0.3F);
}

TEST_F(AvatarMotionTest, StandsStillWhenTheServerFallsSilent) {
    for (std::uint32_t tick = 0; tick < 10; ++tick) {
        add(first_tick_ + tick);
    }
    auto east = 0.0F;
    for (int frame = 0; frame < 200; ++frame) {
        east = advance();
    }
    const auto guessed = 3.0 * (PersonPath::kGuessSeconds + PersonPath::kFadeSeconds / 2.0);
    EXPECT_NEAR(east, 9 * kMetresPerTick + guessed, 0.01F);
    EXPECT_NEAR(motion_.poses().front().metres_per_second, 0.0F, 0.01F);
}

/// Servers name those who stand still in every tick or only now and then. Once they walk they
/// must be seen as soon with either, and go from where they stood.
TEST_F(AvatarMotionTest, WhoeverStoodForLongIsSoonSeenWalking) {
    auto tick = first_tick_;
    const auto show = [&](float east, bool is_told) {
        if (is_told) {
            heard_ = {{1, tick, moved_by(kOrigin, {east, 0, 0}), {}, 0, 1}, tick};
        }
        // Somebody else gives the time.
        tell(tick, {2, tick, moved_by(kOrigin, {0, 0, 5}), {}, 0, 1});
        for (int frame = 0; frame < kFramesPerTick; ++frame) {
            motion_.advance(kFrameSeconds);
        }
        ++tick;
        for (const auto& pose : motion_.poses()) {
            if (pose.player == PlayerId{1}) {
                return pose.offset.x();
            }
        }
        return NAN;
    };
    for (const int ticks_between : {1, 15, 20}) {
        for (int i = 0; i < 300; ++i) {
            EXPECT_NEAR(show(0.0F, i < 20 || i % ticks_between == 0), 0.0F, 0.001F);
        }
        show(0.0F, true);
        auto last = 0.0F;
        for (int i = 1; i <= 60; ++i) {
            const auto east = show(static_cast<float>(i + 1) * kMetresPerTick, true);
            EXPECT_GE(east - last, -0.001F);
            EXPECT_LE(east - last, 1.6F * kMetresPerTick) << i;
            if (i > 15) {
                EXPECT_GT(east, (static_cast<float>(i) - 7.0F) * kMetresPerTick)
                    << "at most 0.23 s late, with news every " << ticks_between;
            }
            last = east;
        }
        // Back to the start for the next one, too far for a walk.
        for (int i = 0; i < 30; ++i) {
            show(0.0F, true);
        }
    }
}

TEST_F(AvatarMotionTest, ANewVisitForgetsTheLast) {
    add(first_tick_ + 10);
    EXPECT_FALSE(std::isnan(advance()));

    AvatarSnapshot nobody;
    nobody.visit = 2;
    motion_.add(nobody, Scene{kOrigin});
    EXPECT_TRUE(std::isnan(advance()));

    visit_ = 3;
    tell(first_tick_, {1, 0, kOrigin, {}, 0, 1});
    EXPECT_FLOAT_EQ(advance(), 0.0F);
}

TEST_F(AvatarMotionTest, WhoeverTheServerMovesAwayIsThereAtOnce) {
    auto tick = first_tick_;
    for (; tick != first_tick_ + 30; ++tick) {
        add(tick);
        advance();
    }
    const auto far = moved_by(kOrigin, {0, 0, 40.0F});
    tell(tick, {1, tick, far, {}, 0, 1});
    motion_.advance(kFrameSeconds);
    EXPECT_NEAR(motion_.poses().front().offset.x(), 0.0F, 0.001F);
    EXPECT_NEAR(motion_.poses().front().offset.z(), 40.0F, 0.001F);
}

TEST_F(AvatarMotionTest, TurnsTheShortWay) {
    constexpr auto kPi = std::numbers::pi_v<float>;
    add(first_tick_, kPi - 0.1F);
    advance();
    add(first_tick_ + 1, -kPi + 0.1F);
    for (int frame = 0; frame < 60; ++frame) {
        advance();
        EXPECT_GT(std::abs(motion_.poses().front().yaw), kPi - 0.11F);
    }
}

TEST_F(AvatarMotionTest, BodyOfSomeoneWhoLeansStaysBehindTheirHead) {
    // They look to the north, their body faces west, and they lean half a metre towards it.
    const avatar::TrackedBody body{.yaw = body::kPi / 2.0F, .eyes = {0.0F, 1.4F, 0.5F}};
    AvatarPose before;
    for (std::uint32_t tick = 0; tick < 60; ++tick) {
        const wire::AvatarState avatar{1, tick, kOrigin, {}, 0.0F, 1.0F};
        motion_.add({.visit = 1,
                     .server_tick = tick,
                     .tick_rate_hz = kTicksPerSecond,
                     .start = kOrigin,
                     .avatars = {avatar},
                     .names = {""},
                     .sightings = {{avatar, tick}},
                     .held = tick % 3 == 0 && tick > 9 ? std::vector<HeldPose>{{PlayerId{1}, tick, tick, body}}
                                                       : std::vector<HeldPose>{}},
                    Scene{kOrigin});
        for (int frame = 0; frame < kFramesPerTick; ++frame) {
            advance();
            const auto& pose = motion_.poses().front();
            if (tick > 3) {
                EXPECT_LT(std::abs(pose.offset.x() - before.offset.x()), 0.04F) << tick;
            }
            before = pose;
        }
    }
    ASSERT_TRUE(before.tracked);
    EXPECT_NEAR(before.yaw, body::kPi / 2.0F, 0.001F);
    EXPECT_NEAR(before.offset.x(), 0.5F, 0.001F);
    EXPECT_NEAR(before.offset.z(), 0.0F, 0.001F);
    EXPECT_NEAR(before.tracked->eyes.z, 0.5F, 0.001F);
}

}  // namespace
}  // namespace vw::client
