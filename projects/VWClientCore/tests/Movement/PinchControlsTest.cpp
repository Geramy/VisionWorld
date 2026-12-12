#include <VWClientCore/Movement/PinchControls.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace vw::client {
namespace {

constexpr float kDegree = std::numbers::pi_v<float> / 180.0F;
constexpr float kFrameSeconds = 1.0F / 90.0F;
constexpr float kNeck = 1.4F;
constexpr GestureReach kReach;

/// A hand that goes from one place to another within a tenth of a second and stays there.
WalkInput push_to(const Pinch& hand, const GestureReach& reach = kReach, bool may_run = true) {
    PinchControls controls;
    controls.set_reach(reach, may_run);
    WalkInput input;
    for (int frame = 0; frame < 900; ++frame) {
        const auto share = std::min(static_cast<float>(frame) / 9.0F, 1.0F);
        input = controls.read(Pinch{1, hand.x * share, hand.y * share, hand.z * share}, {{}, kNeck},
                              kFrameSeconds);
    }
    return input;
}

/// A push of `metres` at an angle to the right of straight ahead.
WalkInput push(float degrees, float metres) {
    return push_to({1, metres * std::sin(degrees * kDegree), 0, -metres * std::cos(degrees * kDegree)});
}

TEST(PinchControlsTest, AFewCentimetresAreAFullPush) {
    EXPECT_FLOAT_EQ(push(0, 0.006F).forward, 0.0F);
    EXPECT_GT(push(0, 0.012F).forward, 0.0F);
    EXPECT_NEAR(push(0, 0.05F).forward, 1.0F, 1e-4F);
    PinchControls controls;
    EXPECT_FLOAT_EQ(controls.read({}, {{}, kNeck}, kFrameSeconds).forward, 0);
}

TEST(PinchControlsTest, SlowWalkingIsEasyToKeep) {
    const auto half_way = push(0, (kReach.start + kReach.full_walk) / 2).forward;
    EXPECT_GT(half_way, 0.3F);
    EXPECT_LT(half_way, 0.4F);
    auto last = 0.0F;
    for (auto metres = 0.005F; metres < 0.05F; metres += 0.001F) {
        const auto now = push(0, metres).forward;
        EXPECT_GE(now, last - 1e-5F) << metres;
        EXPECT_LT(now - last, 0.06F) << metres;
        last = now;
    }
}

TEST(PinchControlsTest, UpIsForwardAndDownIsBack) {
    EXPECT_NEAR(push_to({1, 0, 0.05F, 0}).forward, 1.0F, 1e-4F);
    EXPECT_NEAR(push_to({1, 0, -0.05F, 0}).forward, -1.0F, 1e-4F);
    EXPECT_NEAR(push_to({1, 0, 0.025F, -0.025F}).forward, 1.0F, 1e-4F);
}

TEST(PinchControlsTest, OnlyAClearlyLongerPushRuns) {
    EXPECT_FLOAT_EQ(push(0, kReach.full_walk + 0.02F).run, 0.0F);
    EXPECT_NEAR(push(0, kReach.full_run + PinchControls::kTrembleMetres).run, 1.0F, 1e-3F);
    EXPECT_NEAR(push(180, 0.4F).run, 1.0F, 1e-3F);
    EXPECT_FLOAT_EQ(push_to({1, 0, 0, -0.4F}, kReach, false).run, 0.0F);
}

TEST(PinchControlsTest, SomeWantToMoveTheirHandMoreOrLess) {
    const Pinch hand{1, 0, 0, -0.03F};
    const auto walks = [&](GestureSize size) {
        return push_to(hand, GestureReach::of(size)).forward;
    };
    EXPECT_GT(walks(GestureSize::Small), walks(GestureSize::Normal));
    EXPECT_GT(walks(GestureSize::Normal), walks(GestureSize::Large));
    EXPECT_GT(walks(GestureSize::Large), 0.0F);
}

TEST(PinchControlsTest, AlmostStraightIsStraight) {
    for (const auto degrees : {-19.0F, -8.0F, 0.0F, 12.0F, 19.0F}) {
        EXPECT_NEAR(push(degrees, 0.2F).right, 0.0F, 1e-4F) << degrees;
        EXPECT_NEAR(push(degrees, 0.2F).forward, 1.0F, 1e-4F) << degrees;
        EXPECT_NEAR(push(180 + degrees, 0.2F).right, 0.0F, 1e-4F) << degrees;
        EXPECT_NEAR(push(180 + degrees, 0.2F).forward, -1.0F, 1e-4F) << degrees;
    }
    // A clear push sideways goes sideways, and nothing jumps in between.
    EXPECT_NEAR(push(90, 0.2F).right, 1.0F, 1e-4F);
    EXPECT_NEAR(push(-90, 0.2F).right, -1.0F, 1e-4F);
    for (auto degrees = 0.0F; degrees < 179.0F; degrees += 1.0F) {
        EXPECT_NEAR(push(degrees, 0.2F).right, push(degrees + 1, 0.2F).right, 0.03F) << degrees;
        EXPECT_GE(push(degrees, 0.2F).forward, push(degrees + 1, 0.2F).forward - 1e-5F) << degrees;
    }
}

}  // namespace
}  // namespace vw::client
