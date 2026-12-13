#include "PlaneGround.hpp"

#include <VWClientCore/Body/BodyMotion.hpp>
#include <VWClientCore/Body/BoneFrames.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

using avatar::Bone;
using avatar::TrackedBody;
using avatar::TrackedHand;
using avatar::Vector3;

constexpr float kFrame = 1.0F / 90.0F;
/// A body whose eyes are a little lower is a little smaller in all else.
constexpr float kExact = 0.003F;

/// Somebody who stands there with a headset on.
class UpperBodyTest : public testing::Test {
protected:
    void show(const TrackedBody* body, float seconds = kFrame) {
        for (auto left = seconds; left > 0.0F; left -= kFrame) {
            motion_.advance({.place = {}, .metres_up = 0.0F, .somebody = {}, .seconds = kFrame, .tracked = body},
                            PlaneGround{0.0F, 0.0F});
        }
    }
    [[nodiscard]] Vector3 at(Bone bone) const { return BoneFrames::place_of(bone, motion_.pose(), shape_); }
    [[nodiscard]] Vector3 eyes() const {
        return (at(Bone::LeftEye) + at(Bone::RightEye)) * 0.5F;
    }

    static TrackedBody upright() {
        return {.yaw = 0.0F, .eyes = {0.0F, 1.63F, 0.11F}, .head = {}, .left = {}, .right = {}};
    }
    static TrackedHand raised(float aside) {
        return {.wrist = {0.35F + aside, 1.65F, 0.25F}, .turn = body::about_z(1.4F), .to_elbow = {}};
    }

    BodyShape shape_;
    BodyMotion motion_{BodyShape{}, 3};
};

TEST_F(UpperBodyTest, EyesAreWhereTheHeadsetIs) {
    struct Way {
        const char* name;
        Vector3 eyes;
        avatar::Rotation head;
    };
    for (const auto& way : {Way{"upright", {0.0F, 1.62F, 0.11F}, {}},
                            Way{"to the side", {0.15F, 1.58F, 0.11F}, body::about_z(-0.2F)},
                            Way{"bowing", {0.0F, 1.35F, 0.5F}, body::about_x(0.9F)},
                            Way{"crouching", {0.0F, 1.1F, 0.2F}, {}},
                            Way{"looking round", {0.0F, 1.62F, 0.09F}, body::about_y(1.0F)}}) {
        auto body = upright();
        body.eyes = way.eyes;
        body.head = way.head;
        show(&body, 2.0F);
        EXPECT_LT(std::hypot(eyes().x - way.eyes.x, eyes().z - way.eyes.z), 0.02F) << way.name;
        EXPECT_NEAR(eyes().y, way.eyes.y + 0.02F, 0.025F) << way.name;
        const auto ahead = at(Bone::LeftEye) - at(Bone::RightEye);
        EXPECT_GT(body::dot(body::unit(ahead), way.head.turn({1.0F, 0.0F, 0.0F})), 0.999F) << way.name;
    }
}

TEST_F(UpperBodyTest, FeetStayWhileSomeoneBowsAndCrouches) {
    auto body = upright();
    show(&body, 2.0F);
    const auto foot = at(Bone::LeftToes);
    body.eyes = {0.1F, 1.2F, 0.35F};
    show(&body, 2.0F);
    EXPECT_LT(body::length(at(Bone::LeftToes) - foot), 0.02F);
}

TEST_F(UpperBodyTest, ArmsHangDownInABow) {
    auto body = upright();
    body.eyes = {0.0F, 1.35F, 0.5F};
    body.head = body::about_x(0.9F);
    show(&body, 2.0F);
    const auto way = body::unit(at(Bone::LeftHand) - at(Bone::LeftUpperArm));
    EXPECT_LT(way.y, -0.93F);
}

TEST_F(UpperBodyTest, WristsAreWhereTheHandsAreWhateverElseMoves) {
    auto body = upright();
    body.left = raised(0.0F);
    body.right = TrackedHand{.wrist = {-0.2F, 1.1F, 0.45F}, .turn = {}, .to_elbow = {}};
    show(&body, 1.0F);
    for (int frame = 0; frame < 200; ++frame) {
        body.left = raised(0.15F * std::sin(static_cast<float>(frame) * 0.1F));
        show(&body);
        EXPECT_LT(body::length(at(Bone::LeftHand) - body.left->wrist), kExact) << frame;
        EXPECT_LT(body::length(at(Bone::RightHand) - body.right->wrist), kExact) << frame;
    }
}

TEST_F(UpperBodyTest, HandThatIsLostStaysAWhileAndThenSinks) {
    auto body = upright();
    body.left = raised(0.0F);
    show(&body, 1.0F);
    body.left.reset();
    show(&body, 0.2F);
    EXPECT_GT(at(Bone::LeftHand).y, 1.6F);
    auto last = at(Bone::LeftHand);
    for (int frame = 0; frame < 180; ++frame) {
        show(&body);
        EXPECT_LT(body::length(at(Bone::LeftHand) - last), 0.04F) << frame;
        last = at(Bone::LeftHand);
    }
    EXPECT_LT(at(Bone::LeftHand).y, 1.0F);
    EXPECT_EQ(motion_.pose().stretch(avatar::BodyPart::LeftArm), 1.0F);
}

TEST_F(UpperBodyTest, HandThatComesBackElsewhereDoesNotJump) {
    auto body = upright();
    body.left = raised(0.0F);
    show(&body, 1.0F);
    body.left.reset();
    show(&body, 0.1F);
    body.left = TrackedHand{.wrist = {0.2F, 1.1F, 0.4F}, .turn = {}, .to_elbow = {}};
    auto last = at(Bone::LeftHand);
    for (int frame = 0; frame < 60; ++frame) {
        show(&body);
        EXPECT_LT(body::length(at(Bone::LeftHand) - last), 0.07F) << frame;
        last = at(Bone::LeftHand);
    }
    EXPECT_LT(body::length(last - body.left->wrist), kExact);
}

TEST_F(UpperBodyTest, WithoutAHeadsetEverythingGoesBackSoftly) {
    auto body = upright();
    body.eyes = {0.0F, 1.2F, 0.4F};
    body.left = raised(0.0F);
    show(&body, 2.0F);
    auto last = eyes();
    for (int frame = 0; frame < 180; ++frame) {
        show(nullptr);
        EXPECT_LT(body::length(eyes() - last), 0.03F) << frame;
        last = eyes();
    }
    EXPECT_GT(last.y, 1.58F);
}

}  // namespace
}  // namespace vw::client
