#include "PlaneGround.hpp"

#include <VWClientCore/Body/BodyMath.hpp>
#include <VWClientCore/Body/BodyMotion.hpp>
#include <VWClientCore/Body/JointShapes.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>

namespace vw::client {
namespace {

using avatar::BodyPose;
using avatar::Bone;
using avatar::JointShape;
using body::about_x;
using body::about_y;
using body::about_z;
using body::degrees;

float share(const BodyPose& pose, JointShape shape) {
    return JointShapes::of(pose)[static_cast<std::size_t>(shape)];
}

float sum(const BodyPose& pose) {
    auto all = 0.0F;
    for (const auto part : JointShapes::of(pose)) {
        all += part;
    }
    return all;
}

TEST(JointShapesTest, NeedsNothingAtRest) { EXPECT_NEAR(sum(BodyPose{}), 0.0F, 1e-5F); }

TEST(JointShapesTest, NeedsOneShapeForOneBentJoint) {
    const auto expect_only = [](Bone bone, const avatar::Rotation& turn, JointShape shape) {
        BodyPose pose;
        pose.turn(bone, turn);
        EXPECT_NEAR(share(pose, shape), 1.0F, 0.001F);
        EXPECT_NEAR(sum(pose), 1.0F, 0.001F);
    };
    const auto right_angle = degrees(90.0F);
    expect_only(Bone::LeftLowerArm, about_y(-right_angle), JointShape::LeftElbow);
    expect_only(Bone::RightLowerArm, about_y(right_angle), JointShape::RightElbow);
    expect_only(Bone::LeftUpperArm, about_z(-right_angle), JointShape::LeftArmDown);
    expect_only(Bone::RightUpperArm, about_z(right_angle), JointShape::RightArmDown);
    expect_only(Bone::LeftUpperArm, about_y(-right_angle), JointShape::LeftArmForward);
    expect_only(Bone::RightUpperArm, about_y(right_angle), JointShape::RightArmForward);
    expect_only(Bone::LeftLowerLeg, about_x(right_angle), JointShape::LeftKnee);
    expect_only(Bone::RightUpperLeg, about_x(-right_angle), JointShape::RightSeat);
    expect_only(Bone::RightUpperLeg, about_x(right_angle), JointShape::RightLegBack);
}

TEST(JointShapesTest, HasAShapeOfItsOwnForBothThighs) {
    BodyPose pose;
    pose.turn(Bone::LeftUpperLeg, about_x(-degrees(90.0F)));
    pose.turn(Bone::RightUpperLeg, about_x(-degrees(60.0F)));
    const auto both = share(pose, JointShape::BothSeat);
    EXPECT_GT(both, 0.2F);
    EXPECT_NEAR(share(pose, JointShape::LeftSeat) + both, 1.0F, 0.001F);
    EXPECT_NEAR(share(pose, JointShape::RightSeat), 0.0F, 1e-5F);
}

TEST(JointShapesTest, LeavesRaisedArmsAndTwistsAlone) {
    BodyPose pose;
    pose.turn(Bone::LeftUpperArm, about_z(degrees(80.0F)));
    pose.turn(Bone::RightLowerArm, about_x(degrees(70.0F)));
    EXPECT_NEAR(sum(pose), 0.0F, 0.001F);
}

TEST(JointShapesTest, NeverGetsLarge) {
    for (auto angle = -180.0F; angle <= 180.0F; angle += 2.0F) {
        BodyPose pose;
        pose.turn(Bone::LeftLowerLeg, about_x(degrees(angle)));
        pose.turn(Bone::LeftLowerArm, about_y(degrees(angle)));
        pose.turn(Bone::LeftUpperLeg, about_x(degrees(angle)));
        for (const auto part : JointShapes::of(pose)) {
            EXPECT_GE(part, 0.0F) << angle;
            EXPECT_LT(part, 3.5F) << angle;
        }
    }
}

TEST(JointShapesTest, StaysCalmWhenALegIsRaisedToTheSide) {
    for (const auto wobble : {-2.0F, 0.0F, 2.0F}) {
        BodyPose pose;
        pose.turn(Bone::LeftUpperLeg, about_y(degrees(wobble)) * about_z(degrees(90.0F + wobble)));
        EXPECT_LT(sum(pose), 0.01F) << wobble;
    }
}

TEST(JointShapesTest, ChangesNoFasterThanTheJointsOfSomebodyWhoRuns) {
    constexpr auto kSeconds = 1.0F / 90.0F;
    // What the steepest part of the growth, at 130 degrees, gives for each radian.
    constexpr auto kSteepest = 6.2F;
    constexpr std::array kJoints{Bone::LeftUpperArm, Bone::LeftLowerArm, Bone::LeftUpperLeg, Bone::LeftLowerLeg,
                                 Bone::RightUpperArm, Bone::RightLowerArm, Bone::RightUpperLeg, Bone::RightLowerLeg};
    const PlaneGround ground{0.0F, 0.0F};
    BodyMotion motion{BodyShape{}, 1};
    BodyPlace place;
    BodyPose pose_before;
    for (int i = 0; i < 360; ++i) {
        place.feet.z -= 4.5F * kSeconds;
        motion.advance({.place = place, .metres_up = 0.0F, .somebody = {}, .seconds = kSeconds}, ground);
        const auto& pose = motion.pose();
        auto turned = 0.0F;
        for (const auto joint : kJoints) {
            const auto turn = pose_before.rotation(joint).inverse() * pose.rotation(joint);
            turned = std::max(turned, 2.0F * std::asin(std::min(1.0F, body::length({turn.x, turn.y, turn.z}))));
        }
        const auto before = JointShapes::of(pose_before);
        const auto now = JointShapes::of(pose);
        for (std::size_t shape = 0; shape < now.size(); ++shape) {
            EXPECT_LE(std::abs(now[shape] - before[shape]), kSteepest * turned + 0.001F) << i << ", " << shape;
        }
        pose_before = pose;
    }
}

}  // namespace
}  // namespace vw::client
