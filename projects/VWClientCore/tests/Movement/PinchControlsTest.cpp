#include <VWClientCore/Movement/PinchControls.hpp>

#include <VWClientCore/Movement/Walker.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <numbers>
#include <optional>

namespace vw::client {
namespace {

constexpr float kDegree = std::numbers::pi_v<float> / 180.0F;
constexpr float kQuarterTurn = 90 * kDegree;
constexpr float kFrameSeconds = 1.0F / 90.0F;

HeldPinches walking(std::uint32_t number, float x, float z) {
    return {.walking = Pinch{number, x, z}, .turning = {}};
}

HeldPinches turning(std::uint32_t number, float x) {
    return {.walking = {}, .turning = Pinch{number, x, 0}};
}

/// A push of `metres` at an angle to the right of straight ahead.
WalkInput push(float degrees, float metres) {
    PinchControls controls{false};
    static_cast<void>(controls.read(walking(1, 0, 0), {}));
    return controls.read(
        walking(1, metres * std::sin(degrees * kDegree), -metres * std::cos(degrees * kDegree)), {});
}

TEST(PinchControlsTest, FurtherIsFasterUpToAFullPush) {
    EXPECT_NEAR(push(0, PinchControls::kStillMetres).forward, 0, 1e-4F);
    EXPECT_NEAR(push(0, (PinchControls::kStillMetres + PinchControls::kFullPushMetres) / 2).forward, 0.5F,
                1e-4F);
    EXPECT_NEAR(push(0, 1).forward, 1.0F, 1e-4F);
    PinchControls controls{false};
    EXPECT_FLOAT_EQ(controls.read({}, {}).forward, 0);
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

class Flat : public IGround<Flat> {
public:
    Flat() = default;

private:
    friend IGround<Flat>;

    [[nodiscard]] GroundPoint do_at(float, float) const { return {}; }
    [[nodiscard]] float do_sea_level() const { return -100.0F; }
};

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
                 {1, std::lerp(from.x, hand.x, share), std::lerp(from.z, hand.z, share)});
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
                 {1, start.x + x * std::cos(part) + z * std::sin(part),
                  start.z + z * std::cos(part) - x * std::sin(part)});
        }
    }

    void step(const PlayerStance& head, const Pinch& hand) {
        head_ = head;
        hand_ = hand;
        if (++frames_ % frames_per_report_ == 0) {
            reported_ = hand;
        }
        auto pinches = walking(1, reported_.x, reported_.z);
        pinches.turning = other_hand_;
        input_ = controls_.read(pinches, head);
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

    static constexpr Pinch kHandAtRest{1, 0.2F, -0.4F};
    static constexpr Pinch kHandPushed{1, 0.2F, -0.6F};

    Flat flat_;
    Walker<Flat> walker_{flat_};
    PinchControls controls_{false};
    PlayerStance head_;
    Pinch hand_ = kHandAtRest;
    Pinch reported_ = kHandAtRest;
    int frames_ = 0;
    int frames_per_report_ = 1;
    std::optional<Pinch> other_hand_;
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
        EXPECT_NEAR(walker_.metres_per_second(), Walker<Flat>::kRunMetresPerSecond, 0.01F);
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
    move_to(head_, {1, ahead.x - 0.09F, ahead.z});
    const auto speed = input_.forward;
    EXPECT_NEAR(speed, 0.5F, 0.01F);
    turn_body(-2 * kQuarterTurn);
    EXPECT_NEAR(input_.forward, speed, 0.01F);
    EXPECT_NEAR(walking_direction(), -90.0F, 0.1F);

    // A hand that goes back to where it started stops them.
    move_to(head_, {1, hand_.x - 0.09F, hand_.z});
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
    move_to({0.5F, -0.7F, 0}, {1, kHandAtRest.x + 0.5F, kHandAtRest.z - 0.7F});
    EXPECT_NEAR(std::hypot(input_.right, input_.forward), 0.0F, 1e-3F);
}

TEST_F(SteeringTest, TheOtherHandChangesNothing) {
    step({}, kHandAtRest);
    move_to({}, kHandPushed);
    const auto direction = walking_direction();
    for (const auto x : {0.0F, 0.3F, -0.5F, 0.8F}) {
        other_hand_ = Pinch{2, x, 0.2F};
        EXPECT_NEAR(walking_direction(), direction, 1e-3F);
        EXPECT_EQ(input_.turns_right, 0);
        EXPECT_FLOAT_EQ(walker_.room().yaw(), 0.0F);
    }
}

/// Turning a wrist moves the place of the pinch by a few centimetres.
TEST_F(SteeringTest, TwistingTheWristChangesNothing) {
    step({}, kHandAtRest);
    move_to({}, {1, kHandAtRest.x + 0.02F, kHandAtRest.z + 0.015F});
    EXPECT_FLOAT_EQ(std::hypot(input_.right, input_.forward), 0.0F);

    move_to({}, kHandPushed);
    for (const auto twist : {-0.04F, 0.04F}) {
        move_to({}, {1, kHandPushed.x + twist, kHandPushed.z + 0.01F});
        EXPECT_NEAR(walking_direction(), 0.0F, 0.01F);
        EXPECT_FLOAT_EQ(walker_.room().yaw(), 0.0F);
    }
}

TEST(PinchControlsTest, DraggingTurnsInStepsForThoseWhoChoseIt) {
    PinchControls controls{true};
    constexpr auto kStep = PinchControls::kMetresPerTurn;
    EXPECT_EQ(controls.read(turning(1, 0), {}).turns_right, 0);
    EXPECT_EQ(controls.read(turning(1, 1.1F * kStep), {}).turns_right, 1);
    EXPECT_EQ(controls.read(turning(1, 0.9F * kStep), {}).turns_right, 0);
    EXPECT_EQ(controls.read(turning(1, 3.1F * kStep), {}).turns_right, 2);
    EXPECT_EQ(controls.read(turning(1, 1.9F * kStep), {}).turns_right, -1);

    // A new pinch starts from its own place.
    EXPECT_EQ(controls.read(turning(2, 9), {}).turns_right, 0);
    EXPECT_EQ(controls.read(turning(2, 9 - 1.1F * kStep), {}).turns_right, -1);

    PinchControls off{false};
    static_cast<void>(off.read(turning(1, 0), {}));
    EXPECT_EQ(off.read(turning(1, 5 * kStep), {}).turns_right, 0);
}

}  // namespace
}  // namespace vw::client
