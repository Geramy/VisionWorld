#include <VWClientCore/Body/ActedBody.hpp>
#include <VWClientCore/Body/BoneFrames.hpp>
#include <VWClientCore/Body/HandJoints.hpp>
#include <VWClientCore/Body/UpperBody.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

using avatar::Bone;
using Side = BodyShape::Side;

Bone next(Bone bone, std::size_t joints) {
    return static_cast<Bone>(static_cast<std::size_t>(bone) + joints);
}

/// Where a headset would see the joints of somebody's hand.
HandJoints joints_of(const avatar::BodyPose& pose, Side side) {
    const BodyShape shape;
    const auto at = [&](Bone bone) { return BoneFrames::place_of(bone, pose, shape); };
    const bool left = side == Side::Left;
    const std::array first{left ? Bone::LeftIndexProximal : Bone::RightIndexProximal,
                           left ? Bone::LeftMiddleProximal : Bone::RightMiddleProximal,
                           left ? Bone::LeftRingProximal : Bone::RightRingProximal,
                           left ? Bone::LeftLittleProximal : Bone::RightLittleProximal,
                           left ? Bone::LeftThumbMetacarpal : Bone::RightThumbMetacarpal};
    HandJoints joints{.elbow = at(left ? Bone::LeftLowerArm : Bone::RightLowerArm),
                      .wrist = at(left ? Bone::LeftHand : Bone::RightHand),
                      .fingers = {}};
    for (std::size_t finger = 0; finger < first.size(); ++finger) {
        for (std::size_t joint = 0; joint < 3; ++joint) {
            joints.fingers[finger][joint] = at(next(first[finger], joint));
        }
        // The end of a finger is not a bone. It is taken as bent like the last one here.
        joints.fingers[finger][3] = joints.fingers[finger][2] * 2.0F - joints.fingers[finger][1];
    }
    return joints;
}

TEST(HandJointsTest, AvatarDoesWhatTheHandDoes) {
    for (const auto act : {ActedBody::Act::Wave, ActedBody::Act::Talk, ActedBody::Act::Point}) {
        ActedBody somebody{3, act};
        UpperBody upper{BodyShape{}};
        for (int frame = 0; frame < 120; ++frame) {
            somebody.advance(0.02F);
            const auto body = somebody.body(0.0F);
            upper.advance(&body, 0.02F);
        }
        avatar::BodyPose pose;
        upper.reach(pose, {BodyShape{}.place(Bone::Hips), {}});
        const auto body = somebody.body(0.0F);
        for (const auto side : {Side::Left, Side::Right}) {
            const auto& shown = side == Side::Left ? body.left : body.right;
            if (!shown) {
                continue;
            }
            const auto found = joints_of(pose, side).as_hand(side);
            ASSERT_TRUE(found);
            EXPECT_LT(body::length(found->wrist - shown->wrist), 0.004F);
            const auto same = found->turn.x * shown->turn.x + found->turn.y * shown->turn.y +
                              found->turn.z * shown->turn.z + found->turn.w * shown->turn.w;
            EXPECT_GT(std::abs(same), 0.9995F);
            for (std::size_t angle = 0; angle < 16; ++angle) {
                if (angle % 4 != 3) {
                    EXPECT_NEAR(found->fingers[angle], shown->fingers[angle], 0.03F) << angle;
                }
            }
        }
    }
}

TEST(HandJointsTest, JointsThatAreAllInOnePlaceAreNoHand) {
    // As in the simulator.
    EXPECT_FALSE(HandJoints{}.as_hand(Side::Left));
}

}  // namespace
}  // namespace vw::client
