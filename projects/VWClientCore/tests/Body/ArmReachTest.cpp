#include <VWClientCore/Body/ArmReach.hpp>
#include <VWClientCore/Body/BodyMath.hpp>
#include <VWClientCore/Body/BoneFrames.hpp>

#include <gtest/gtest.h>

#include <random>

namespace vw::client {
namespace {

using avatar::Bone;
using avatar::Rotation;
using avatar::TrackedHand;
using avatar::Vector3;
using Side = BodyShape::Side;

class ArmReachTest : public testing::Test {
protected:
    avatar::BodyPose reach(const TrackedHand& hand, Side side = Side::Left) {
        avatar::BodyPose pose;
        ArmReach arm{shape_, side};
        arm.write({shape_.place(Bone::UpperChest), {}}, hand, 1.0F, pose);
        return pose;
    }
    [[nodiscard]] Vector3 at(Bone bone, const avatar::BodyPose& pose) const {
        return BoneFrames::place_of(bone, pose, shape_);
    }

    BodyShape shape_;
};

TEST_F(ArmReachTest, WristIsExactlyWhereItShouldBe) {
    std::mt19937 random{1};
    std::uniform_real_distribution<float> number{-1.0F, 1.0F};
    for (const auto side : {Side::Left, Side::Right}) {
        const bool is_left = side == Side::Left;
        const auto shoulder = shape_.place(is_left ? Bone::LeftUpperArm : Bone::RightUpperArm);
        for (int i = 0; i < 4000; ++i) {
            const Vector3 way{number(random), number(random), number(random)};
            const auto metres = 0.22F + 0.36F * std::abs(number(random));
            const TrackedHand hand{.wrist = shoulder + body::unit(way) * metres,
                                   .turn = body::unit(Rotation{number(random), number(random), number(random), 1.1F})};
            const auto pose = reach(hand, side);
            const auto wrist = at(is_left ? Bone::LeftHand : Bone::RightHand, pose);
            ASSERT_LT(body::length(wrist - hand.wrist), 0.001F) << way.x << " " << way.y << " " << way.z;
        }
    }
}

TEST_F(ArmReachTest, HandIsTurnedAsItShouldBe) {
    const TrackedHand hand{.wrist = {0.25F, 1.3F, 0.35F}, .turn = body::about_y(-1.2F) * body::about_x(0.7F)};
    const auto pose = reach(hand);
    auto turn = Rotation{};
    for (const auto bone : {Bone::LeftShoulder, Bone::LeftUpperArm, Bone::LeftLowerArm, Bone::LeftHand}) {
        turn = turn * pose.rotation(bone);
    }
    const auto same = turn.x * hand.turn.x + turn.y * hand.turn.y + turn.z * hand.turn.z + turn.w * hand.turn.w;
    EXPECT_GT(std::abs(same), 0.9999F);
}

TEST_F(ArmReachTest, ElbowHangsUnderAHandInFront) {
    const auto pose = reach({.wrist = {0.2F, 1.25F, 0.35F}, .turn = {}});
    const auto elbow = at(Bone::LeftLowerArm, pose);
    EXPECT_LT(elbow.y, 1.25F);
    EXPECT_GT(elbow.x, 0.15F);
}

TEST_F(ArmReachTest, ElbowGoesWhereItWasSeen) {
    const Vector3 wrist{0.25F, 1.3F, 0.3F};
    // With the elbow lifted to the side, as of someone who drinks.
    const auto pose = reach({.wrist = wrist, .turn = {}, .to_elbow = {0.22F, 0.05F, -0.1F}});
    EXPECT_GT(at(Bone::LeftLowerArm, pose).y, 1.28F);
}

TEST_F(ArmReachTest, RightArmIsTheMirrorImage) {
    const TrackedHand left{.wrist = {0.3F, 1.5F, 0.3F},
                           .turn = body::unit(Rotation{0.3F, -0.5F, 0.2F, 0.8F}),
                           .to_elbow = {0.05F, -0.2F, -0.1F}};
    const TrackedHand right{.wrist = body::mirrored(left.wrist),
                            .turn = body::mirrored(left.turn),
                            .to_elbow = body::mirrored(left.to_elbow)};
    const auto elbow = at(Bone::LeftLowerArm, reach(left));
    const auto other = body::mirrored(at(Bone::RightLowerArm, reach(right, Side::Right)));
    EXPECT_LT(body::length(elbow - other), 0.001F);
}

TEST_F(ArmReachTest, NobodyGetsAnEndlessArm) {
    const auto pose = reach({.wrist = {1.8F, 1.4F, 0.0F}, .turn = {}});
    EXPECT_LE(pose.stretch(avatar::BodyPart::LeftArm), 1.25F);
    EXPECT_LT(at(Bone::LeftHand, pose).x, 0.9F);
}

TEST_F(ArmReachTest, ForearmDoesNotSnapWhenAHandTurnsOver) {
    ArmReach arm{shape_, Side::Left};
    avatar::BodyPose pose;
    auto last = 0.0F;
    // From palm down to palm up, and a little further both ways.
    for (int degree = 20; degree >= -200; --degree) {
        const TrackedHand hand{.wrist = {0.5F, 1.39F, 0.1F}, .turn = body::about_x(body::degrees(static_cast<float>(degree)))};
        arm.write({shape_.place(Bone::UpperChest), {}}, hand, 1.0F, pose);
        const auto& turn = pose.rotation(Bone::LeftLowerArmTwist);
        const auto now = 2.0F * std::atan2(turn.x, turn.w);
        if (degree < 20) {
            EXPECT_LT(std::abs(body::shortest_turn(last, now)), body::degrees(4.0F)) << degree;
        }
        last = now;
    }
}

}  // namespace
}  // namespace vw::client
