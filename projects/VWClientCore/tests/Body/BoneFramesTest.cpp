#include <VWClientCore/Body/BoneFrames.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

using avatar::Bone;
using avatar::Vector3;

class BoneFramesTest : public testing::Test {
protected:
    /// Where a point that belongs to one bone ends up in the world.
    [[nodiscard]] Vector3 moved(Bone bone, const Vector3& point, const BodyPlace& place = {},
                                bool with_hands = true) {
        return moved(static_cast<std::size_t>(bone), point, place, with_hands);
    }
    [[nodiscard]] Vector3 moved(avatar::HelperBone helper, const Vector3& point, const BodyPlace& place = {}) {
        return moved(avatar::Skeleton::kBones.size() + static_cast<std::size_t>(helper), point, place, true);
    }
    [[nodiscard]] Vector3 moved(std::size_t frame, const Vector3& point, const BodyPlace& place, bool with_hands) {
        BoneFrames::write(pose_, shape_, place, with_hands, frames_);
        return frames_[frame].place_of(point);
    }
    static void expect_near(const Vector3& a, const Vector3& b) {
        EXPECT_LT(body::length(a - b), 0.0005F) << a.x << ' ' << a.y << ' ' << a.z;
    }

    avatar::BodyPose pose_;
    BodyShape shape_;
    std::array<BoneFrames::Frame, BoneFrames::kCount> frames_{};
};

TEST_F(BoneFramesTest, RestPoseOnlyPutsTheBodyInItsPlace) {
    const BodyPlace place{.feet = {10.0F, 2.0F, -5.0F}, .yaw = 0.0F, .scale = 2.0F};
    // At yaw 0 people look along -z, so their left is towards -x.
    expect_near(moved(Bone::LeftHand, {0.5F, 1.0F, 0.1F}, place), {9.0F, 4.0F, -5.2F});
}

TEST_F(BoneFramesTest, BonesTakeAlongWhatHangsOnThem) {
    pose_.turn(Bone::LeftUpperArm, body::about_z(-body::kPi / 2));
    const auto shoulder = shape_.place(Bone::LeftUpperArm);
    const auto hand = shape_.place(Bone::LeftHand);
    expect_near(moved(Bone::LeftHand, hand),
                shoulder.x > 0 ? Vector3{-(shoulder.x + hand.y - shoulder.y), shoulder.y - hand.x + shoulder.x, -hand.z}
                               : Vector3{});
    expect_near(BoneFrames::place_of(Bone::RightHand, pose_, shape_), shape_.place(Bone::RightHand));
}

TEST_F(BoneFramesTest, TheSamePoseFitsEveryPlace) {
    const BodyPlace place{.feet = {30.0F, 4.0F, -50.0F}, .yaw = 2.3F, .scale = 0.7F};
    pose_.turn(Bone::Hips, body::about_y(0.4F) * body::about_x(0.2F));
    pose_.turn(Bone::RightUpperArm, body::about_z(0.9F));
    pose_.turn(Bone::LeftUpperLeg, body::about_x(-0.6F));
    pose_.stretch(avatar::BodyPart::RightArm, 1.2F);
    pose_.set_face(avatar::FaceShape::JawOpen, 0.5F);
    for (const auto bone : {Bone::Hips, Bone::Head, Bone::Jaw, Bone::RightHand, Bone::RightIndexDistal, Bone::LeftFoot}) {
        expect_near(moved(bone, shape_.place(bone), place),
                    place.to_world(BoneFrames::place_of(bone, pose_, shape_)));
    }
}

TEST_F(BoneFramesTest, WithoutHandsTheFingersFollowTheHand) {
    const auto finger = shape_.place(Bone::LeftIndexDistal);
    const BodyPlace place{.feet = {3.0F, 1.0F, 2.0F}, .yaw = 0.7F, .scale = 1.5F};
    pose_.turn(Bone::LeftLowerArm, body::about_z(-0.8F));
    const auto straight = moved(Bone::LeftIndexDistal, finger, place);
    pose_.turn(Bone::LeftIndexProximal, body::about_z(-1.0F));
    EXPECT_GT(body::length(moved(Bone::LeftIndexDistal, finger, place) - straight), 0.01F);
    expect_near(moved(Bone::LeftIndexDistal, finger, place, false), straight);
}

TEST_F(BoneFramesTest, ASkirtGoesWithTheLegsAndWithTheBody) {
    const auto knee = shape_.place(Bone::LeftLowerLeg);
    const Vector3 hem{0.0F, knee.y, knee.z + 0.1F};
    const BodyPlace place{.feet = {10.0F, 2.0F, -5.0F}, .yaw = 0.0F, .scale = 2.0F};
    const auto still = moved(avatar::HelperBone::SkirtFront, hem, place);
    EXPECT_LT(body::length(still - moved(Bone::Hips, hem, place)), 0.1F);
    pose_.turn(Bone::LeftUpperLeg, body::about_x(-0.8F));
    const auto lifted = moved(avatar::HelperBone::SkirtFront, hem, place) - still;
    // At yaw 0 the front is towards -z.
    EXPECT_LT(lifted.z, -0.3F);
    EXPECT_GT(lifted.y, 0.1F);
}

TEST_F(BoneFramesTest, FaceShapesMoveTheJawAndTheEyes) {
    const auto chin = shape_.place(Bone::Jaw) + Vector3{0.0F, -0.05F, 0.08F};
    const auto shut = moved(Bone::Jaw, chin);
    pose_.set_face(avatar::FaceShape::JawOpen, 1.0F);
    EXPECT_LT(moved(Bone::Jaw, chin).y, shut.y - 0.005F);
}

TEST_F(BoneFramesTest, HiddenHeadIsOnePointAndNothingElseChanges) {
    const BodyPlace place{.feet = {1.0F, 2.0F, 3.0F}, .yaw = 0.4F, .scale = 1.1F};
    const auto neck = moved(Bone::Neck, shape_.place(Bone::Neck), place);
    const auto before = frames_;
    BoneFrames::hide_head(shape_, frames_);
    for (const auto bone : {Bone::Neck, Bone::Head, Bone::Jaw, Bone::RightEye}) {
        const auto& rows = frames_[static_cast<std::size_t>(bone)].rows;
        expect_near({rows[3], rows[7], rows[11]}, neck);
        EXPECT_EQ(rows[0], 0.0F);
        EXPECT_EQ(rows[10], 0.0F);
    }
    for (const auto bone : {Bone::UpperChest, Bone::LeftShoulder, Bone::RightHand}) {
        EXPECT_EQ(frames_[static_cast<std::size_t>(bone)].rows, before[static_cast<std::size_t>(bone)].rows);
    }
}

}  // namespace
}  // namespace vw::client
