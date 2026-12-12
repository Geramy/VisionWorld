#include <VWClientCore/World/AvatarMotion.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <numbers>

namespace vw::client {
namespace {

constexpr std::uint16_t kTicksPerSecond = 30;
constexpr int kFramesPerTick = 3;
constexpr float kFrameSeconds = 1.0F / (kTicksPerSecond * kFramesPerTick);
constexpr float kMetresPerTick = 0.1F;

/// Near a corner, so walkers cross into another sector.
const wire::WorldPosition kOrigin{4, -7, wire::Vec3{1023.0F, 0, 1.0F}};

class AvatarMotionTest : public testing::Test {
protected:
    /// One player who walks east at a steady 3 m/s.
    void add(std::uint32_t tick, float yaw = 0.0F) {
        const auto east = static_cast<float>(tick - first_tick_) * kMetresPerTick;
        const auto place = moved_by(kOrigin, {east, 0, 0});
        motion_.add({visit_, tick, kTicksPerSecond, kOrigin, {{1, 0, place, {}, yaw, 1}}});
    }

    float advance() {
        motion_.advance(kFrameSeconds);
        return motion_.poses().empty() ? NAN : motion_.poses().front().offset.x();
    }

    AvatarMotion motion_;
    std::uint32_t visit_ = 1;
    /// Close to where the counter wraps around.
    std::uint32_t first_tick_ = std::numeric_limits<std::uint32_t>::max() - 50;
};

TEST_F(AvatarMotionTest, KnowsWhatPeopleAreCalled) {
    motion_.add({visit_, first_tick_, kTicksPerSecond, kOrigin, {{1, 0, kOrigin, {}, 0, 1}}, {"Ada"}});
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
    const auto newest = 199 * kMetresPerTick;
    EXPECT_NEAR(last, newest - AvatarMotion::kDelayTicks * kMetresPerTick, 0.15F);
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
    EXPECT_NEAR(east, 9 * kMetresPerTick, 0.001F);
    EXPECT_NEAR(motion_.poses().front().metres_per_second, 0.0F, 0.01F);
}

TEST_F(AvatarMotionTest, ANewVisitForgetsTheLast) {
    add(first_tick_ + 10);
    EXPECT_FALSE(std::isnan(advance()));

    AvatarSnapshot nobody;
    nobody.visit = 2;
    motion_.add(nobody);
    EXPECT_TRUE(std::isnan(advance()));

    visit_ = 3;
    add(first_tick_);
    EXPECT_FLOAT_EQ(advance(), 0.0F);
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

}  // namespace
}  // namespace vw::client
