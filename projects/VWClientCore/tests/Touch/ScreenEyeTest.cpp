#include <VWClientCore/Touch/ScreenEye.hpp>

#include <gtest/gtest.h>

#include <cmath>

namespace vw::client {
namespace {

constexpr float kTolerance = 1e-4F;
constexpr ScreenShape kWide{.width = 956, .height = 440};

void expect_way(const Ray& ray, float x, float y, float z) {
    EXPECT_NEAR(ray.direction.x(), x, kTolerance);
    EXPECT_NEAR(ray.direction.y(), y, kTolerance);
    EXPECT_NEAR(ray.direction.z(), z, kTolerance);
}

class ScreenEyeTest : public testing::Test {
protected:
    ScreenEyeTest() { eye_.fit(kWide); }

    ScreenEye eye_{1.6F};
};

TEST_F(ScreenEyeTest, LooksStraightAheadThroughTheMiddle) {
    const auto ray = eye_.through({478, 220});
    expect_way(ray, 0, 0, -1);
    EXPECT_FLOAT_EQ(ray.origin.y(), 1.6F);
}

TEST_F(ScreenEyeTest, SeesAFixedAngleAcrossTheShortSide) {
    const auto up = eye_.through({478, 0});
    EXPECT_NEAR(std::atan2(up.direction.y(), -up.direction.z()) * 180.0F / std::numbers::pi_v<float>,
                ScreenEye::kShortSideDegrees / 2.0F, 0.01F);
    const auto wide = eye_.points_per_unit();
    eye_.fit({.width = 440, .height = 956});
    EXPECT_FLOAT_EQ(eye_.points_per_unit(), wide);
}

TEST_F(ScreenEyeTest, TheWorldFollowsTheFinger) {
    eye_.drag(50, 0);
    EXPECT_GT(eye_.pose().yaw, 0.0F) << "a finger to the right turns to the left";
    eye_.drag(0, 50);
    EXPECT_GT(eye_.pose().pitch, 0.0F) << "a finger downwards looks up";
}

TEST_F(ScreenEyeTest, AStillStickDoesNotTurn) {
    eye_.turn_with_stick(0.15F, -0.15F, 1.0F);
    EXPECT_FLOAT_EQ(eye_.pose().yaw, 0.0F);
    EXPECT_FLOAT_EQ(eye_.pose().pitch, 0.0F);
}

TEST_F(ScreenEyeTest, AStickTurnsInTheDirectionAndAtTheRateItIsPushed) {
    const auto seconds = 1.0F / 60.0F;
    eye_.turn_with_stick(0.5F, 0.25F, seconds);
    const auto first = eye_.pose();
    EXPECT_LT(first.yaw, 0.0F) << "right turns to the right";
    EXPECT_GT(first.pitch, 0.0F) << "up looks up";

    eye_.turn_with_stick(1.0F, -0.25F, seconds);
    EXPECT_NEAR(eye_.pose().yaw, 3.0F * first.yaw, kTolerance);
    EXPECT_NEAR(eye_.pose().pitch, 0.0F, kTolerance);

    const auto turned = eye_.pose();
    eye_.turn_with_stick(0.0F, 0.0F, seconds);
    EXPECT_FLOAT_EQ(eye_.pose().yaw, turned.yaw);
    EXPECT_FLOAT_EQ(eye_.pose().pitch, turned.pitch);
}

TEST_F(ScreenEyeTest, TheLookSpeedChangesOnlyControllerTurns) {
    const auto turn = [](float scale) {
        ScreenEye eye{1.6F};
        eye.fit(kWide);
        eye.turn_with_stick(1.0F, 1.0F, 1.0F / 60.0F, scale);
        return eye.pose();
    };
    const auto slow = turn(0.5F);
    const auto normal = turn(1.0F);
    const auto fast = turn(1.5F);
    eye_.drag(-15.0F, 15.0F); // The original 900 points per second.
    EXPECT_FLOAT_EQ(normal.yaw, eye_.pose().yaw);
    EXPECT_FLOAT_EQ(normal.pitch, eye_.pose().pitch);
    EXPECT_NEAR(slow.yaw, normal.yaw * 0.5F, kTolerance);
    EXPECT_NEAR(fast.yaw, normal.yaw * 1.5F, kTolerance);
    EXPECT_NEAR(slow.pitch, normal.pitch * 0.5F, kTolerance);
    EXPECT_NEAR(fast.pitch, normal.pitch * 1.5F, kTolerance);
}

TEST_F(ScreenEyeTest, AStickTurnsTheSameAmountInTheSameTime) {
    ScreenEye slower{1.6F};
    slower.fit(kWide);
    for (int frame = 0; frame < 6; ++frame) {
        eye_.turn_with_stick(-0.5F, -0.5F, 1.0F / 60.0F);
    }
    for (int frame = 0; frame < 3; ++frame) {
        slower.turn_with_stick(-0.5F, -0.5F, 1.0F / 30.0F);
    }
    EXPECT_GT(eye_.pose().yaw, 0.0F);
    EXPECT_LT(eye_.pose().pitch, 0.0F);
    EXPECT_NEAR(eye_.pose().yaw, slower.pose().yaw, kTolerance);
    EXPECT_NEAR(eye_.pose().pitch, slower.pose().pitch, kTolerance);
}

TEST_F(ScreenEyeTest, DoesNotTipOver) {
    eye_.drag(0, 10000);
    EXPECT_FLOAT_EQ(eye_.pose().pitch, ScreenEye::kSteepest);
    eye_.drag(0, -30000);
    EXPECT_FLOAT_EQ(eye_.pose().pitch, -ScreenEye::kSteepest);
}

TEST_F(ScreenEyeTest, TurnsTheWayOfASpotToo) {
    eye_.face(std::numbers::pi_v<float> / 2.0F);
    expect_way(eye_.through({478, 220}), -1, 0, 0);
    const auto right = eye_.through({900, 220});
    EXPECT_LT(right.direction.z(), 0.0F) << "to the right of west is north";
    const auto length = std::hypot(right.direction.x(), right.direction.y(), right.direction.z());
    EXPECT_NEAR(length, 1.0F, kTolerance);
}

TEST_F(ScreenEyeTest, NodsBeforeItTurns) {
    eye_.face(std::numbers::pi_v<float> / 2.0F);
    eye_.drag(0, 10000);
    const auto ray = eye_.through({478, 220});
    expect_way(ray, -std::cos(ScreenEye::kSteepest), std::sin(ScreenEye::kSteepest), 0);
}

}  // namespace
}  // namespace vw::client
