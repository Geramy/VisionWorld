#include <VWBot/Crowd/Gait.hpp>

#include <gtest/gtest.h>

#include <cmath>

namespace vw::bot {
namespace {

constexpr float kStep = 1.0F / 30.0F;
constexpr float kSpeed = 1.4F;

wire::Vec3 walking(float heading) {
    return {kSpeed * std::cos(heading), 0.0F, kSpeed * std::sin(heading)};
}

TEST(GaitTest, ReachesTheWantedSpeedAndStopsAgainLittleByLittle) {
    Gait gait;
    EXPECT_LT(gait.towards(walking(0.0F), kStep).x() / kStep, 0.12F);
    wire::Vec3 step;
    for (int i = 0; i < 15; ++i) {
        step = gait.towards(walking(0.0F), kStep);
    }
    EXPECT_NEAR(step.x() / kStep, kSpeed, 0.001F);
    EXPECT_GT(gait.towards({}, kStep).x() / kStep, kSpeed - 0.12F);
    for (int i = 0; i < 15; ++i) {
        step = gait.towards({}, kStep);
    }
    EXPECT_EQ(step.x(), 0.0F);
}

TEST(GaitTest, TurnsBackWithoutAJerk) {
    Gait gait;
    auto last = gait.towards(walking(0.0F), kStep);
    for (int i = 0; i < 90; ++i) {
        const auto step = gait.towards(walking(i < 30 ? 0.0F : 3.0F), kStep);
        EXPECT_LT(std::hypot(step.x() - last.x(), step.z() - last.z()) / kStep, 0.12F) << i;
        const auto turn = std::atan2(step.z(), step.x()) - std::atan2(last.z(), last.x());
        EXPECT_LT(std::abs(turn), Gait::kRadiansPerSecond * kStep + 0.001F) << i;
        last = step;
    }
    EXPECT_NEAR(gait.velocity().x(), walking(3.0F).x(), 0.001F);
    EXPECT_NEAR(gait.velocity().z(), walking(3.0F).z(), 0.001F);
}

TEST(GaitTest, UnevenTimeDoesNotChangeTheSpeed) {
    Gait gait;
    for (int i = 0; i < 100; ++i) {
        const auto seconds = i % 2 == 0 ? 0.01F : 0.06F;
        const auto step = gait.towards(walking(0.0F), seconds);
        if (i > 40) {
            EXPECT_NEAR(step.x() / seconds, kSpeed, 0.001F);
        }
    }
    EXPECT_EQ(gait.towards(walking(0.0F), 0.0F).x(), 0.0F);
}

}  // namespace
}  // namespace vw::bot
