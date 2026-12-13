#include <VWClientCore/Body/Hanging.hpp>

#include <gtest/gtest.h>

#include <array>

namespace vw::client {
namespace {

using avatar::Bone;
using avatar::BodyPoint;
using avatar::Vector3;

class HangingTest : public testing::Test {
protected:
    void pose() {
        BoneFrames::write(pose_, shape_, {.feet = {30.0F, 4.0F, -50.0F}, .yaw = 2.3F, .scale = 1.3F}, true, bones_);
    }
    /// Points on all sides of the thing, so that a turn shows as well.
    void expect_same(const BoneFrames::Frame& a, const BoneFrames::Frame& b) {
        for (const auto& point : {Vector3{}, Vector3{0.1F, 0, 0}, Vector3{0, 0.1F, 0}, Vector3{0, 0, 0.1F}}) {
            EXPECT_LT(body::length(a.place_of(point) - b.place_of(point)), 0.0002F);
        }
    }

    avatar::AvatarLook look_;
    avatar::BodyProportions proportions_{look_};
    avatar::BodyPose pose_;
    BodyShape shape_;
    std::array<BoneFrames::Frame, BoneFrames::kCount> bones_{};
};

TEST_F(HangingTest, LiesOnTheNamedPointWithItsUpAndForward) {
    BoneFrames::write(pose_, shape_, {.yaw = -body::kPi}, true, bones_);
    for (const auto point : {BodyPoint::Face, BodyPoint::LeftWrist, BodyPoint::RightHand}) {
        const auto& record = avatar::Skeleton::kPoints[point];
        const auto frame = Hanging::at(point, proportions_).frame(bones_, shape_);
        const auto own = frame.place_of({});
        EXPECT_LT(body::length(own - record.position), 0.001F) << record.name;
        EXPECT_LT(body::length(frame.place_of({0, 1, 0}) - own - record.up), 0.01F) << record.name;
        EXPECT_LT(body::length(frame.place_of({0, 0, 1}) - own - record.forward), 0.01F) << record.name;
    }
}

TEST_F(HangingTest, GoesWithItsBone) {
    const auto glasses = Hanging::at(BodyPoint::Face, proportions_);
    pose();
    const auto before = glasses.frame(bones_, shape_).place_of({});
    pose_.turn(Bone::Head, body::about_x(0.6F));
    pose();
    const auto after = glasses.frame(bones_, shape_).place_of({});
    EXPECT_GT(body::length(after - before), 0.05F);
    const auto rest = shape_.place(Bone::Head) + glasses.place;
    EXPECT_LT(body::length(after - bones_[static_cast<std::size_t>(Bone::Head)].place_of(rest)), 0.0002F);
}

TEST_F(HangingTest, ChangesTheBoneWithoutAJumpAndBack) {
    pose_.turn(Bone::Head, body::about_y(0.4F) * body::about_x(0.2F));
    pose_.turn(Bone::RightUpperArm, body::about_z(0.9F));
    pose_.turn(Bone::RightLowerArm, body::about_y(1.4F));
    pose_.turn(Bone::RightHand, body::about_x(-0.7F));
    pose();
    const auto worn = Hanging::at(BodyPoint::Face, proportions_);
    const auto taken = worn.onto(Bone::RightHand, bones_, shape_);
    EXPECT_EQ(taken.bone, Bone::RightHand);
    expect_same(taken.frame(bones_, shape_), worn.frame(bones_, shape_));
    expect_same(taken.onto(Bone::Head, bones_, shape_).frame(bones_, shape_), worn.frame(bones_, shape_));

    pose_.turn(Bone::RightUpperArm, body::about_z(0.2F));
    pose();
    EXPECT_GT(body::length(taken.frame(bones_, shape_).place_of({}) - worn.frame(bones_, shape_).place_of({})), 0.1F);
}

TEST_F(HangingTest, StaysWhereItIsWhenABoneHasShrunkToAPoint) {
    pose();
    BoneFrames::hide_head(shape_, bones_);
    const auto worn = Hanging::at(BodyPoint::Face, proportions_);
    EXPECT_EQ(worn.onto(Bone::RightHand, bones_, shape_).bone, Bone::Head);
}

TEST_F(HangingTest, GrowsWithThePartOfTheBodyAndDisappearsAtSizeNothing) {
    look_.set_slider(avatar::LookSlider::HeadSize, 1.0F);
    const avatar::BodyProportions large{look_};
    auto hat = Hanging::at(BodyPoint::HeadTop, large);
    EXPECT_GT(hat.size, 1.0F);
    hat.size = 0.0F;
    pose();
    const auto frame = hat.frame(bones_, shape_);
    EXPECT_LT(body::length(frame.place_of({1, 1, 1}) - frame.place_of({})), 1e-6F);
}

}  // namespace
}  // namespace vw::client
