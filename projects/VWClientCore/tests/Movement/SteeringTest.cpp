#include "SteeringTest.hpp"

namespace vw::client {
namespace {

constexpr float kQuarterTurn = 90 * kDegree;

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
    move_to(head_, {1, ahead.x - 0.03F, 1, ahead.z});
    EXPECT_NEAR(walking_direction(), 90.0F, 0.1F);
    const auto speed = input_.forward;
    EXPECT_GT(speed, 0.25F);
    EXPECT_LT(speed, 0.6F);
    turn_body(-2 * kQuarterTurn);
    EXPECT_NEAR(input_.forward, speed, 0.01F);
    EXPECT_NEAR(walking_direction(), -90.0F, 0.1F);

    // A hand that goes back to where it started stops them.
    move_to(head_, {1, hand_.x - 0.03F, 1, hand_.z});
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

/// A pinch while the body turns, as a hand really does: a little after the head.
TEST_F(SteeringTest, AHandThatComesAfterTheTurningHeadIsNotAPush) {
    for (const auto frames_late : {3, 6, 9, 15}) {
        controls_ = {};
        head_ = {};
        hand_ = kHandAtRest;
        fastest_ = 0.0F;
        step({}, kHandAtRest);
        turn_body(60 * kDegree, frames_late);
        EXPECT_FLOAT_EQ(fastest_, 0.0F) << frames_late;
    }
}

TEST_F(SteeringTest, SittingDownAndStandingUpIsNotAPush) {
    step({}, kHandAtRest);
    for (const auto rise : {-0.45F, 0.45F}) {
        const auto from = hand_;
        const auto neck = neck_;
        for (int frame = 1; frame <= 90; ++frame) {
            const auto share = static_cast<float>(frame) / 90;
            const auto risen = rise * share * share * (3.0F - 2.0F * share);
            neck_ = neck + risen;
            step({}, {1, from.x, from.y + risen, from.z});
        }
        EXPECT_FLOAT_EQ(fastest_, 0.0F);
    }
}

TEST_F(SteeringTest, AHandThatLiesStillWhileTheHeadMovesDoesNotPush) {
    step({}, kHandAtRest);
    for (int frame = 1; frame <= 90; ++frame) {
        neck_ -= 0.002F;
        step({0, -0.002F * static_cast<float>(frame), 0}, kHandAtRest);
    }
    EXPECT_FLOAT_EQ(fastest_, 0.0F);
}

TEST_F(SteeringTest, HowFarTheHandWentDoesNotMatterForSlowingDown) {
    step({}, kHandAtRest);
    move_to({}, {1, kHandAtRest.x, kHandAtRest.y, kHandAtRest.z - 0.4F});
    EXPECT_NEAR(input_.forward, 1.0F, 1e-3F);
    move_to({}, {1, hand_.x, hand_.y, hand_.z + 0.015F}, 0.2F);
    static_cast<void>(walking_direction());
    EXPECT_LT(input_.forward, 0.7F);
    EXPECT_GT(input_.forward, 0.3F);
    move_to({}, {1, hand_.x, hand_.y, hand_.z + 0.03F}, 0.2F);
    static_cast<void>(walking_direction());
    EXPECT_FLOAT_EQ(input_.forward, 0.0F);
}

TEST_F(SteeringTest, AHandThatSinksSlowlyDoesNotPush) {
    step({}, kHandAtRest);
    move_to({}, {1, kHandAtRest.x, kHandAtRest.y - 0.03F, kHandAtRest.z}, 20.0F);
    EXPECT_FLOAT_EQ(fastest_, 0.0F);
}

TEST_F(SteeringTest, TheWalkAnswersAtOnce) {
    step({}, kHandAtRest);
    const auto frames_until_push = [&] {
        for (int frame = 1;; ++frame) {
            step({}, {1, hand_.x, hand_.y, hand_.z - 0.2F * kFrameSeconds});
            if (input_.forward > 0.0F) {
                return frame;
            }
        }
    };
    // The time in which a hand goes 8 mm at 20 cm a second.
    EXPECT_LE(frames_until_push(), 4);
}

TEST_F(SteeringTest, APushCountsWhileTheHeadTurns) {
    for (const auto degrees : {-60.0F, 60.0F}) {
        controls_ = {};
        head_ = {};
        hand_ = kHandAtRest;
        step({}, kHandAtRest);
        move_to({0, 0, degrees * kDegree / 2}, kHandAtRest, 0.5F);
        move_to({0, 0, degrees * kDegree}, {1, kHandAtRest.x, kHandAtRest.y, kHandAtRest.z - 0.05F}, 0.5F);
        move_to(head_, hand_, 0.3F);
        EXPECT_GT(std::hypot(input_.right, input_.forward), 0.9F) << degrees;
    }
}

/// Turning a wrist moves the place of the pinch a little.
TEST_F(SteeringTest, TwistingTheWristChangesNothing) {
    step({}, kHandAtRest);
    move_to({}, {1, kHandAtRest.x + 0.004F, 1, kHandAtRest.z + 0.004F});
    EXPECT_FLOAT_EQ(fastest_, 0.0F);

    move_to({}, kHandPushed);
    for (const auto twist : {-0.01F, 0.01F}) {
        move_to({}, {1, kHandPushed.x + twist, 1, kHandPushed.z});
        EXPECT_NEAR(walking_direction(), 0.0F, 0.01F);
        EXPECT_FLOAT_EQ(walker_.room().yaw(), 0.0F);
    }
}

}  // namespace
}  // namespace vw::client
