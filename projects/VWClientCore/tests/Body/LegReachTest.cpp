#include <VWClientCore/Body/LegReach.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

using avatar::Bone;
using avatar::Vector3;

class LegReachTest : public testing::Test {
protected:
    /// Where the ankle ends up with the bones turned like this.
    [[nodiscard]] Vector3 ankle(const Vector3& hip, const LegReach::Bend& bend) const {
        return knee(hip, bend) + bend.lower.turn(shape_.between(Bone::LeftLowerLeg, Bone::LeftFoot));
    }
    [[nodiscard]] Vector3 knee(const Vector3& hip, const LegReach::Bend& bend) const {
        return hip + bend.upper.turn(shape_.between(Bone::LeftUpperLeg, Bone::LeftLowerLeg));
    }

    BodyShape shape_;
    LegReach leg_{shape_, BodyShape::Side::Left};
    Vector3 hip_ = shape_.place(Bone::LeftUpperLeg);
};

TEST_F(LegReachTest, AnkleGetsWhereItShouldBe) {
    for (const auto& way : {Vector3{0.0F, 0.05F, 0.0F}, Vector3{0.1F, 0.1F, 0.3F}, Vector3{-0.1F, 0.4F, -0.2F}}) {
        const auto goal = shape_.place(Bone::LeftFoot) + way;
        const auto bend = leg_.bend(hip_, goal, {0.0F, 0.0F, 1.0F});
        EXPECT_LT(body::length(ankle(hip_, bend) - goal), 0.001F);
    }
}

TEST_F(LegReachTest, KneePointsForwards) {
    const auto bend = leg_.bend(hip_, shape_.place(Bone::LeftFoot) + Vector3{0.0F, 0.3F, 0.0F}, {0.0F, 0.0F, 1.0F});
    EXPECT_GT(knee(hip_, bend).z, hip_.z + 0.15F);
}

TEST_F(LegReachTest, LegStaysWholeWhenTheGroundIsTooFarAway) {
    const auto bend = leg_.bend(hip_, hip_ - Vector3{0.0F, 5.0F, 0.0F}, {0.0F, 0.0F, 1.0F});
    EXPECT_GT(ankle(hip_, bend).y, 0.0F);
    EXPECT_LT(ankle(hip_, bend).y, 0.2F);
}

TEST_F(LegReachTest, FootLiesOnASlope) {
    const auto flat = leg_.goal({}, {}, 0.0F, {});
    const auto uphill = leg_.goal({}, {}, 0.0F, {.height = 0.0F, .rise_x = 0.0F, .rise_z = 0.3F});
    EXPECT_NEAR(flat.foot.turn({0.0F, 0.0F, 1.0F}).y, 0.0F, 0.001F);
    const auto toes = uphill.foot.turn({0.0F, 0.0F, 1.0F});
    EXPECT_NEAR(toes.y / toes.z, 0.3F, 0.001F);
}

}  // namespace
}  // namespace vw::client
