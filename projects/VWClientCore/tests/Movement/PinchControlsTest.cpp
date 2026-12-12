#include <VWClientCore/Movement/PinchControls.hpp>

#include <VWClientCore/Movement/Walker.hpp>

#include "FlatGround.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <numbers>

namespace vw::client {
namespace {

constexpr float kDegree = std::numbers::pi_v<float> / 180.0F;
constexpr float kQuarterTurn = 90 * kDegree;
constexpr float kFrameSeconds = 1.0F / 90.0F;

/// A push of `metres` at an angle to the right of straight ahead.
WalkInput push(float degrees, float metres) {
    PinchControls controls;
    static_cast<void>(controls.read(Pinch{1, 0, 0, 0}, {}, kFrameSeconds));
    const Pinch pushed{1, metres * std::sin(degrees * kDegree), 0, -metres * std::cos(degrees * kDegree)};
    WalkInput input;
    for (int frame = 0; frame < 900; ++frame) {
        input = controls.read(pushed, {}, kFrameSeconds);
    }
    return input;
}

TEST(PinchControlsTest, FurtherIsFasterUpToAFullPush) {
    EXPECT_NEAR(push(0, PinchControls::kStillMetres).forward, 0, 1e-4F);
    EXPECT_NEAR(push(0, (PinchControls::kStillMetres + PinchControls::kFullPushMetres) / 2).forward, 0.5F,
                1e-4F);
    EXPECT_NEAR(push(0, 1).forward, 1.0F, 1e-4F);
    PinchControls controls;
    EXPECT_FLOAT_EQ(controls.read({}, {}, kFrameSeconds).forward, 0);
}

TEST(PinchControlsTest, OnlyAClearlyLongerPushRuns) {
    EXPECT_FLOAT_EQ(push(0, PinchControls::kFullPushMetres + 0.04F).run, 0.0F);
    EXPECT_NEAR(push(0, PinchControls::kFullRunMetres).run, 1.0F, 1e-3F);
    EXPECT_NEAR(push(180, 0.4F).run, 1.0F, 1e-3F);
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

/// Someone who holds a pinch while they look around or turn their body.
class SteeringTest : public testing::Test {
protected:
    /// Moves head and hand evenly to new places, then lets the speed settle.
    void move_to(const PlayerStance& head, const Pinch& hand, float seconds = 1.0F) {
        const auto frames = static_cast<int>(seconds / kFrameSeconds);
        const auto from_head = head_;
        const auto from = hand_;
        for (int frame = 1; frame <= frames; ++frame) {
            const auto share = static_cast<float>(frame) / static_cast<float>(frames);
            step({std::lerp(from_head.x, head.x, share), std::lerp(from_head.z, head.z, share),
                  std::lerp(from_head.yaw, head.yaw, share)},
                 {1, std::lerp(from.x, hand.x, share), 1, std::lerp(from.z, hand.z, share)});
        }
    }

    /// The whole body turns on the spot and takes the hand along.
    void turn_body(float angle) {
        constexpr int kFrames = 90;
        const auto start = head_;
        const auto hand = hand_;
        for (int frame = 1; frame <= kFrames; ++frame) {
            const auto part = angle * static_cast<float>(frame) / kFrames;
            const auto x = hand.x - start.x;
            const auto z = hand.z - start.z;
            step({start.x, start.z, start.yaw + part},
                 {1, start.x + x * std::cos(part) + z * std::sin(part), 1,
                  start.z + z * std::cos(part) - x * std::sin(part)});
        }
    }

    void step(const PlayerStance& head, const Pinch& hand) {
        head_ = head;
        hand_ = hand;
        if (++frames_ % frames_per_report_ == 0) {
            reported_ = hand;
        }
        input_ = controls_.read(reported_, head, kFrameSeconds);
        const auto before = walker_.room();
        walker_.step(input_, head, kFrameSeconds);
        const auto x = walker_.room().x() - before.x();
        const auto z = walker_.room().z() - before.z();
        direction_ = std::atan2(-x, -z);
    }

    /// Which way they walk, as a yaw in degrees, once the speed has settled.
    float walking_direction() {
        for (int frame = 0; frame < 180; ++frame) {
            step(head_, hand_);
        }
        return direction_ / kDegree;
    }

    static constexpr Pinch kHandAtRest{1, 0.2F, 1, -0.4F};
    static constexpr Pinch kHandPushed{1, 0.2F, 1, -0.6F};

    FlatGround flat_;
    Walker<FlatGround> walker_{flat_};
    PinchControls controls_;
    PlayerStance head_;
    Pinch hand_ = kHandAtRest;
    Pinch reported_ = kHandAtRest;
    int frames_ = 0;
    int frames_per_report_ = 1;
    WalkInput input_;
    float direction_ = 0.0F;
};

TEST_F(SteeringTest, TurningTheHeadTurnsTheWalkByAsMuch) {
    step({}, kHandAtRest);
    move_to({}, kHandPushed);
    EXPECT_NEAR(walking_direction(), 0.0F, 0.01F);

    for (const auto degrees : {90.0F, 30.0F, -90.0F}) {
        move_to({0, 0, degrees * kDegree}, kHandPushed);
        EXPECT_NEAR(walking_direction(), degrees, 0.01F);
        EXPECT_NEAR(walker_.metres_per_second(), Pace{}.walk, 0.01F);
    }
}

TEST_F(SteeringTest, LookingAroundWhileWalkingCurvesThePath) {
    step({}, kHandAtRest);
    move_to({}, kHandPushed);
    auto last = direction_ / kDegree;
    for (auto degrees = 1.0F; degrees <= 45.0F; degrees += 1.0F) {
        move_to({0, 0, degrees * kDegree}, kHandPushed, 0.05F);
        const auto now = direction_ / kDegree;
        EXPECT_GE(now, last);
        EXPECT_NEAR(now, degrees, 5.0F);
        last = now;
    }
}

TEST_F(SteeringTest, TurningTheWholeBodyIsNotAPush) {
    step({}, kHandAtRest);
    turn_body(kQuarterTurn);
    EXPECT_NEAR(std::hypot(input_.right, input_.forward), 0.0F, 1e-3F);

    // The same while walking: they keep going where they face, no faster.
    const auto ahead = hand_;
    move_to(head_, {1, ahead.x - 0.09F, 1, ahead.z});
    EXPECT_NEAR(walking_direction(), 90.0F, 0.1F);
    const auto speed = input_.forward;
    EXPECT_NEAR(speed, 0.5F, 0.01F);
    turn_body(-2 * kQuarterTurn);
    EXPECT_NEAR(input_.forward, speed, 0.01F);
    EXPECT_NEAR(walking_direction(), -90.0F, 0.1F);

    // A hand that goes back to where it started stops them.
    move_to(head_, {1, hand_.x - 0.09F, 1, hand_.z});
    static_cast<void>(walking_direction());
    EXPECT_NEAR(std::hypot(input_.right, input_.forward), 0.0F, 1e-3F);
}

TEST_F(SteeringTest, HandsMayReportLessOftenThanFramesAreDrawn) {
    frames_per_report_ = 3;
    step({}, kHandAtRest);
    turn_body(kQuarterTurn);
    EXPECT_NEAR(std::hypot(input_.right, input_.forward), 0.0F, 1e-3F);
}

TEST_F(SteeringTest, LeaningOrSteppingWithTheHandIsNotAPush) {
    step({}, kHandAtRest);
    move_to({0.5F, -0.7F, 0}, {1, kHandAtRest.x + 0.5F, 1, kHandAtRest.z - 0.7F});
    EXPECT_NEAR(std::hypot(input_.right, input_.forward), 0.0F, 1e-3F);
}

/// Turning a wrist moves the place of the pinch by a few centimetres.
TEST_F(SteeringTest, TwistingTheWristChangesNothing) {
    step({}, kHandAtRest);
    move_to({}, {1, kHandAtRest.x + 0.02F, 1, kHandAtRest.z + 0.015F});
    EXPECT_FLOAT_EQ(std::hypot(input_.right, input_.forward), 0.0F);

    move_to({}, kHandPushed);
    for (const auto twist : {-0.04F, 0.04F}) {
        move_to({}, {1, kHandPushed.x + twist, 1, kHandPushed.z + 0.01F});
        EXPECT_NEAR(walking_direction(), 0.0F, 0.01F);
        EXPECT_FLOAT_EQ(walker_.room().yaw(), 0.0F);
    }
}

}  // namespace
}  // namespace vw::client
