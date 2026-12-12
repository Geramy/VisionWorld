#include <VWClientCore/Body/Gaze.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

using avatar::Vector3;

constexpr float kFrameSeconds = 1.0F / 90.0F;

TEST(GazeTest, LooksAtSomebodyNearMostOfTheTime) {
    Gaze gaze{7};
    const Vector3 somebody{0.7F, 0.1F, 1.5F};
    const auto there = std::atan2(somebody.x, somebody.z);
    int looked = 0;
    for (int frame = 0; frame < 9000; ++frame) {
        gaze.advance(somebody, 0.0F, kFrameSeconds);
        looked += std::abs(gaze.head().yaw + gaze.eyes().yaw - there) < body::degrees(3.0F) ? 1 : 0;
    }
    EXPECT_GT(looked, 4500);
    EXPECT_LT(looked, 8900);
}

TEST(GazeTest, NobodyTwistsTheirNeckForSomeoneBehindThem) {
    Gaze gaze{7};
    for (int frame = 0; frame < 4000; ++frame) {
        gaze.advance(Vector3{0.5F, 0.0F, -1.0F}, 0.0F, kFrameSeconds);
        EXPECT_LT(std::abs(gaze.head().yaw), body::degrees(56.0F));
    }
}

TEST(GazeTest, EyesGetThereBeforeTheHead) {
    Gaze gaze{7};
    for (int frame = 0; frame < 6; ++frame) {
        gaze.advance(Vector3{0.4F, 0.0F, 1.0F}, 0.0F, kFrameSeconds);
    }
    EXPECT_GT(gaze.eyes().yaw, gaze.head().yaw);
    avatar::BodyPose pose;
    gaze.write_eyes_to(pose);
    EXPECT_GT(pose.face(avatar::FaceShape::EyeLookOutLeft), 0.2F);
    EXPECT_GT(pose.face(avatar::FaceShape::EyeLookInRight), 0.2F);
    EXPECT_EQ(pose.face(avatar::FaceShape::EyeLookInLeft), 0.0F);
}

}  // namespace
}  // namespace vw::client
