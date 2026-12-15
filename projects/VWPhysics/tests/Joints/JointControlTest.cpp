#include <VWPhysics/Core/Moving.hpp>
#include <VWPhysics/Joints/JointControl.hpp>

#include <gtest/gtest.h>

#include <cmath>

namespace vw::physics {
namespace {

constexpr float kStep = 1.0F / 30.0F;
constexpr float kDeg = 3.14159265F / 180.0F;

Stand level_stand() {
    return {globe::Place::above({0.0, 1.0, 0.0}, 100.0), Turn{}};
}

TEST(JointControlTest, HingeCollectiveClampsToPhysicalLimitsAndHoldsWhenReleased) {
    JointControl collective({
        .kind = JointKind::Hinge,
        .anchor_offset = {-0.3F, 0.0F, 0.0F},
        .handle_length = 0.4F,
        .min_a = 0.0F,
        .max_a = 45.0F * kDeg,
        .rest_a = 0.0F,
        .return_spring = 0.0F,
        .damping = 12.0F,
    });
    const auto parent = level_stand();

    // Pull the hand way past the 45° physical stop (nearly 85° forward).
    const auto far_forward = moved_on(parent.place, {-0.3F, 0.05F, -0.5F});
    for (int i = 0; i < 40; ++i) {
        collective.step_hand(parent, far_forward, kStep);
    }
    EXPECT_LE(collective.value_a(), 45.0F * kDeg + 1e-4F);
    EXPECT_GT(collective.unit_a(), 0.95F);

    // Release: because return_spring == 0, the collective lever stays where the pilot left it.
    const float held = collective.value_a();
    for (int i = 0; i < 40; ++i) {
        collective.step_free(kStep);
    }
    EXPECT_NEAR(collective.value_a(), held, 0.02F);

    // Pull backward past the 0° stop: must never go below min_a.
    const auto far_back = moved_on(parent.place, {-0.3F, 0.1F, 0.5F});
    for (int i = 0; i < 40; ++i) {
        collective.step_hand(parent, far_back, kStep);
    }
    EXPECT_GE(collective.value_a(), 0.0F);
    EXPECT_LT(collective.unit_a(), 0.05F);
}

TEST(JointControlTest, GimbalCyclicEnforcesCircularLimitAndSpringsBackToCenter) {
    const float max_rad = 25.0F * kDeg;
    JointControl cyclic({
        .kind = JointKind::Gimbal,
        .anchor_offset = {0.0F, 0.0F, -0.2F},
        .handle_length = 0.45F,
        .min_a = -max_rad,
        .max_a = max_rad,
        .min_b = -max_rad,
        .max_b = max_rad,
        .rest_a = 0.0F,
        .rest_b = 0.0F,
        .return_spring = 40.0F,
        .damping = 12.0F,
        .circular_limit = true,
    });
    const auto parent = level_stand();

    // Pull diagonally forward-right past both limits.
    const auto corner = moved_on(parent.place, {0.6F, 0.2F, -0.8F});
    for (int i = 0; i < 40; ++i) {
        cyclic.step_hand(parent, corner, kStep);
    }
    const float radial = std::hypot(cyclic.value_a() / max_rad, cyclic.value_b() / max_rad);
    EXPECT_LE(radial, 1.001F);
    EXPECT_GT(cyclic.normalized_a(), 0.5F);
    EXPECT_GT(cyclic.normalized_b(), 0.5F);

    // Release: spring centers the cyclic stick smoothly back to (0, 0).
    for (int i = 0; i < 60; ++i) {
        cyclic.step_free(kStep);
    }
    EXPECT_NEAR(cyclic.value_a(), 0.0F, 0.01F);
    EXPECT_NEAR(cyclic.value_b(), 0.0F, 0.01F);
}

TEST(JointControlTest, SliderThrottleMovesAlongLocalForwardAxisWithinStops) {
    JointControl throttle({
        .kind = JointKind::Slider,
        .anchor_offset = {0.2F, 0.1F, 0.0F},
        .min_a = 0.0F,
        .max_a = 0.30F,
        .rest_a = 0.0F,
        .return_spring = 0.0F,
        .damping = 10.0F,
    });
    const auto parent = level_stand();
    const auto hand = moved_on(parent.place, {0.2F, 0.1F, -0.50F});
    for (int i = 0; i < 40; ++i) {
        throttle.step_hand(parent, hand, kStep);
    }
    EXPECT_NEAR(throttle.value_a(), 0.30F, 0.01F);
    const auto grip = throttle.handle_stand(parent);
    const auto offset = Real3::from(grip.place - parent.place);
    EXPECT_NEAR(offset.x, 0.2F, 0.01F);
    EXPECT_NEAR(offset.y, 0.1F, 0.01F);
    EXPECT_NEAR(offset.z, -0.30F, 0.01F);
}

TEST(JointControlTest, HandleStandFollowsParentRotation) {
    JointControl stick({
        .kind = JointKind::Gimbal,
        .anchor_offset = {0.0F, 0.0F, 0.0F},
        .handle_length = 0.5F,
        .min_a = -0.5F,
        .max_a = 0.5F,
        .min_b = -0.5F,
        .max_b = 0.5F,
    });
    stick.set_values(0.0F, 0.0F);
    // Rotate parent 90 degrees about +Z so parent +Y points along world -X.
    const Turn rotated_parent{0.0F, 0.0F, std::sin(3.14159265F * 0.25F),
                              std::cos(3.14159265F * 0.25F)};
    const auto grip = stick.handle_stand({globe::Place{0, 0, 0}, rotated_parent});
    const auto offset = Real3::from(grip.place - globe::Place{0, 0, 0});
    EXPECT_NEAR(offset.x, -0.5F, 0.01F);
    EXPECT_NEAR(offset.y, 0.0F, 0.01F);
}

}  // namespace
}  // namespace vw::physics
