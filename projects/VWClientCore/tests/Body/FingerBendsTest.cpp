#include <VWClientCore/Body/BodyMath.hpp>
#include <VWClientCore/Body/BoneFrames.hpp>
#include <VWClientCore/Body/FingerBends.hpp>

#include <gtest/gtest.h>

#include <random>

namespace vw::client {
namespace {

using avatar::Bone;
using avatar::Vector3;
using Side = BodyShape::Side;

constexpr std::array kFirst{Bone::LeftIndexProximal, Bone::LeftMiddleProximal, Bone::LeftRingProximal,
                            Bone::LeftLittleProximal, Bone::LeftThumbMetacarpal};

/// Where the joints of a left hand are that a pose bends.
FingerBends::Joints joints_of(const avatar::BodyPose& pose) {
    const BodyShape shape;
    FingerBends::Joints joints;
    for (std::size_t finger = 0; finger < kFirst.size(); ++finger) {
        auto turn = avatar::Rotation{};
        auto at = Vector3{};
        for (std::size_t joint = 0; joint < 3; ++joint) {
            const auto bone = static_cast<Bone>(static_cast<std::size_t>(kFirst[finger]) + joint);
            joints[finger][joint] = at;
            turn = turn * pose.rotation(bone);
            // The tip lies on from the last joint.
            const auto way = joint < 2 ? shape.between(bone, static_cast<Bone>(static_cast<std::size_t>(bone) + 1))
                                       : shape.between(static_cast<Bone>(static_cast<std::size_t>(bone) - 1), bone);
            at = at + turn.turn(way);
        }
        joints[finger][3] = at;
    }
    return joints;
}

TEST(FingerBendsTest, FindsTheAnglesThatAHandWasBentBy) {
    std::mt19937 random{5};
    std::uniform_real_distribution<float> number{0.0F, 1.0F};
    for (int i = 0; i < 2000; ++i) {
        FingerBends::Angles angles{};
        for (std::size_t angle = 0; angle < angles.size(); ++angle) {
            const bool spreads = angle >= avatar::TrackedHand::kThumb ? angle % 2 == 1 : angle % 4 == 1;
            angles[angle] = spreads ? 0.5F * number(random) - 0.25F : 1.0F * number(random);
        }
        avatar::BodyPose pose;
        FingerBends::write(angles, Side::Left, 1.0F, pose);
        const auto found = FingerBends::of(joints_of(pose));
        for (std::size_t angle = 0; angle < angles.size(); ++angle) {
            ASSERT_NEAR(found[angle], angles[angle], 0.01F) << angle;
        }
    }
}

TEST(FingerBendsTest, FistClosesDownwards) {
    FingerBends::Angles fist{};
    for (std::size_t finger = 0; finger < 4; ++finger) {
        fist[4 * finger] = fist[4 * finger + 2] = fist[4 * finger + 3] = body::degrees(80.0F);
    }
    for (const auto side : {Side::Left, Side::Right}) {
        avatar::BodyPose pose;
        FingerBends::write(fist, side, 1.0F, pose);
        const auto left = side == Side::Left;
        const auto hand = BoneFrames::place_of(left ? Bone::LeftHand : Bone::RightHand, pose, {});
        const auto end = BoneFrames::place_of(left ? Bone::LeftMiddleDistal : Bone::RightMiddleDistal, pose, {});
        EXPECT_LT(end.y, hand.y - 0.03F);
        EXPECT_LT(std::abs(end.x - hand.x), 0.11F);
    }
}

TEST(FingerBendsTest, WildAnglesStayWithinAHand) {
    FingerBends::Angles wild;
    wild.fill(40.0F);
    avatar::BodyPose pose;
    FingerBends::write(wild, Side::Left, 1.0F, pose);
    const auto& turn = pose.rotation(Bone::LeftIndexIntermediate);
    EXPECT_LT(2.0F * std::acos(std::abs(turn.w)), body::degrees(150.0F));
}

}  // namespace
}  // namespace vw::client
