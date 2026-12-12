#include <VWShared/Avatar/BodyProportions.hpp>

#include <gtest/gtest.h>

#include <limits>

namespace vw::avatar {
namespace {

AvatarLook with(LookSlider slider, float amount) {
    AvatarLook look;
    look.set_slider(slider, amount);
    return look;
}

TEST(BodyProportionsTest, TheDefaultIsTheStandardBody) {
    const BodyProportions body{AvatarLook{}};
    for (std::size_t index = 0; index < Skeleton::kBones.size(); ++index) {
        const auto bone = Skeleton::kBones.id_at(index);
        const auto difference = body.position(bone) - Skeleton::kBones[bone].position;
        EXPECT_NEAR(difference.x, 0.0F, 1e-5F);
        EXPECT_NEAR(difference.y, 0.0F, 1e-5F);
        EXPECT_NEAR(difference.z, 0.0F, 1e-5F);
    }
    // The app's shader still draws the eyes 1.6 mm above the eye bones.
    EXPECT_NEAR(body.eye_height(), Skeleton::kEyeHeightMetres, 0.002F);
    EXPECT_NEAR(body.height(), Skeleton::kHeightMetres, 1e-4F);
}

TEST(BodyProportionsTest, EyesFollowTheHeight) {
    const BodyProportions tall{with(LookSlider::Height, 1.0F)};
    const BodyProportions small{with(LookSlider::Height, -1.0F)};
    EXPECT_NEAR(tall.height(), 2.05F, 0.01F);
    EXPECT_NEAR(small.height(), 1.45F, 0.01F);
    const BodyProportions standard{AvatarLook{}};
    const auto share = standard.eye_height() / standard.height();
    EXPECT_NEAR(tall.eye_height() / tall.height(), share, 1e-4F);
    EXPECT_NEAR(small.eye_height() / small.height(), share, 1e-4F);
}

TEST(BodyProportionsTest, LongLegsLiftTheBodyAndKeepTheFeetOnTheGround) {
    const BodyProportions standard{AvatarLook{}};
    const BodyProportions body{with(LookSlider::LegLength, 1.0F)};
    EXPECT_GT(body.leg_length(), standard.leg_length() + 0.07F);
    EXPECT_NEAR(body.eye_height() - standard.eye_height(),
                body.leg_length() - standard.leg_length(), 1e-5F);
    EXPECT_NEAR(body.position(BodyPoint::LeftFoot).y, 0.0F, 1e-5F);
    EXPECT_NEAR(body.position(Bone::LeftFoot).y, standard.position(Bone::LeftFoot).y, 1e-5F);
}

TEST(BodyProportionsTest, PointsFollowTheirBones) {
    const BodyProportions standard{AvatarLook{}};
    const BodyProportions body{with(LookSlider::ArmLength, 1.0F)};
    EXPECT_GT(body.position(BodyPoint::LeftHand).x, standard.position(BodyPoint::LeftHand).x);
    EXPECT_NEAR(body.position(BodyPoint::HeadTop).y, standard.position(BodyPoint::HeadTop).y,
                1e-5F);
}

TEST(AvatarLookTest, KeepsSlidersInRange) {
    EXPECT_EQ(with(LookSlider::Weight, 7.0F).slider(LookSlider::Weight), 1.0F);
    EXPECT_EQ(with(LookSlider::Weight, -7.0F).slider(LookSlider::Weight), -1.0F);
    EXPECT_EQ(with(LookSlider::Age, -1.0F).slider(LookSlider::Age), 0.0F);
    EXPECT_EQ(with(LookSlider::Weight, std::numeric_limits<float>::quiet_NaN()), AvatarLook{});
    EXPECT_NEAR(with(LookSlider::EyeSize, 0.5F).slider(LookSlider::EyeSize), 0.5F, 0.005F);
}

TEST(AvatarLookTest, WearsOneItemInEachSlot) {
    AvatarLook look;
    look.wear(LookSlot::Hair, {LookItemId{7}, 0x40'20'10});
    EXPECT_EQ(look.item(LookSlot::Hair).id, LookItemId{7});
    EXPECT_EQ(look.item(LookSlot::Shoes), AvatarLook::Item{});
    EXPECT_NE(look, AvatarLook{});
}

}  // namespace
}  // namespace vw::avatar
