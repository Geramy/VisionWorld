#include <VWShared/Avatar/IPoseSource.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <limits>

namespace vw::avatar {
namespace {

constexpr float kHalf = 0.70710678F;

/// Turns the head, as sure of it as the test says.
class TurnedHead : public IPoseSource<TurnedHead> {
public:
    static constexpr BodyPart kPart = BodyPart::Head;

    TurnedHead(Certainty certainty, const Rotation& rotation)
        : certainty_(certainty), rotation_(rotation) {}

private:
    friend class IPoseSource<TurnedHead>;
    [[nodiscard]] Certainty do_certainty() const { return certainty_; }
    void do_write(BodyPose& pose) const { pose.turn(Bone::Head, rotation_); }

    Certainty certainty_;
    Rotation rotation_;
};

TEST(BodyPoseTest, StartsInTheRestPose) {
    const BodyPose pose;
    EXPECT_EQ(pose.rotation(Bone::LeftHand), Rotation{});
    EXPECT_EQ(pose.hips(), (Vector3{0.0F, 1.0F, 0.0F}));
    EXPECT_EQ(pose.face(FaceShape::JawOpen), 0.0F);
    EXPECT_EQ(pose.certainty(BodyPart::LeftLeg), Certainty::Rest);
}

TEST(BodyPoseTest, KeepsFaceShapesInRange) {
    BodyPose pose;
    pose.set_face(FaceShape::JawOpen, 1.5F);
    EXPECT_EQ(pose.face(FaceShape::JawOpen), 1.0F);
    pose.set_face(FaceShape::JawOpen, -0.5F);
    EXPECT_EQ(pose.face(FaceShape::JawOpen), 0.0F);
    pose.set_face(FaceShape::JawOpen, std::numeric_limits<float>::quiet_NaN());
    EXPECT_EQ(pose.face(FaceShape::JawOpen), 0.0F);
}

TEST(BodyPoseTest, TheMoreCertainSourceWinsInAnyOrder) {
    const Rotation left{0.0F, kHalf, 0.0F, kHalf};
    const TurnedHead tracked{Certainty::Tracked, left};
    const TurnedHead estimated{Certainty::Estimated, left.inverse()};

    BodyPose one;
    EXPECT_TRUE(tracked.write_to(one));
    EXPECT_FALSE(estimated.write_to(one));
    BodyPose other;
    EXPECT_TRUE(estimated.write_to(other));
    EXPECT_TRUE(tracked.write_to(other));
    EXPECT_EQ(one, other);
    EXPECT_EQ(one.rotation(Bone::Head), left);
}

TEST(BodyPoseTest, ASourceThatKnowsNothingWritesNothing) {
    BodyPose pose;
    EXPECT_FALSE((TurnedHead{Certainty::Rest, Rotation{kHalf, 0.0F, 0.0F, kHalf}}.write_to(pose)));
    EXPECT_EQ(pose, BodyPose{});
}

TEST(RotationTest, TurnsFirstByTheRightHandSide) {
    const Rotation about_y{0.0F, kHalf, 0.0F, kHalf};
    const Rotation about_x{kHalf, 0.0F, 0.0F, kHalf};
    const auto turned = (about_x * about_y).turn({0.0F, 0.0F, 1.0F});
    // Forward goes to the left, which turning about x leaves alone.
    EXPECT_NEAR(turned.x, 1.0F, 1e-6F);
    EXPECT_NEAR(turned.y, 0.0F, 1e-6F);
    EXPECT_NEAR(turned.z, 0.0F, 1e-6F);
}

}  // namespace
}  // namespace vw::avatar
