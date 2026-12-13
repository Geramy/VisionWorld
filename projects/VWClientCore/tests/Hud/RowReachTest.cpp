#include <VWClientCore/Hud/RowReach.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <numbers>
#include <vector>

namespace vw::client {
namespace {

using avatar::Vector3;

constexpr float kDegree = std::numbers::pi_v<float> / 180.0F;

Vector3 way(float yaw, float pitch) {
    return {-std::sin(yaw * kDegree) * std::cos(pitch * kDegree), std::sin(pitch * kDegree),
            -std::cos(yaw * kDegree) * std::cos(pitch * kDegree)};
}

/// Five discs 1.75 m from the eye, 4 degrees apart, around `yaw` to the left.
std::vector<RoundTarget> discs(const Vector3& eye, float yaw, float pitch = -23.0F) {
    std::vector<RoundTarget> all;
    for (int i = -2; i <= 2; ++i) {
        const auto turn = yaw - 4.0F * static_cast<float>(i);
        const auto at = eye + way(turn, pitch) * 1.75F;
        all.push_back({{at.x, at.y, at.z},
                       {0.046F * std::cos(turn * kDegree), 0, -0.046F * std::sin(turn * kDegree)},
                       {0, 0.046F, 0}});
    }
    return all;
}

/// As the simulator opened it in front of the player: from 1.77 m ahead to 0.21 m behind, and
/// from 0.45 m below the eyes.
class RowReachTest : public testing::Test {
protected:
    std::optional<float> metres(float yaw, float pitch = -23.0F) {
        return reach_.metres(kEye, RowPlane::of(kEye, discs(kEye, yaw, pitch)), kHalf);
    }

    static constexpr Vector3 kHalf{0.993F, 0.5F, 0.993F};
    static constexpr Vector3 kEye{0, -0.05F, 0.779F};
    RowReach reach_;
};

TEST_F(RowReachTest, HangsAMetreAway) {
    EXPECT_FLOAT_EQ(metres(0).value_or(0), 1.0F);
}

TEST_F(RowReachTest, ComesNearerInsteadOfLeavingTheBox) {
    const auto lower = metres(0, -30);
    ASSERT_TRUE(lower);
    EXPECT_LT(*lower, 1.0F);
    EXPECT_NEAR(*lower, 0.8F, 0.03F);
    const auto aside = metres(80);
    ASSERT_TRUE(aside);
    EXPECT_GT(*aside, 0.6F);
}

/// The row hangs 30 degrees below the middle of the view.
TEST_F(RowReachTest, GoesAlongUpButNotFarDown) {
    EXPECT_TRUE(metres(0, 40 - 30));
    EXPECT_TRUE(metres(0, -20 - 30));
    EXPECT_FALSE(metres(0, -40 - 30));
    EXPECT_TRUE(metres(0, -15 - 30)) << "and comes back";
}

TEST_F(RowReachTest, IsGoneBehindThePlayer) {
    EXPECT_FALSE(metres(180));
    EXPECT_FALSE(metres(140));
}

TEST_F(RowReachTest, NeedsMoreRoomToComeBack) {
    metres(0);
    auto last = 0.0F;
    while (metres(last)) {
        last += 1;
    }
    EXPECT_FALSE(metres(last - 1));
    auto first = last;
    while (!metres(first)) {
        first -= 1;
    }
    EXPECT_LT(first, last - 1);
}

TEST_F(RowReachTest, IsGoneForSomebodyOutsideTheBox) {
    const Vector3 eye{3, 0, 0.5F};
    EXPECT_FALSE(reach_.metres(eye, RowPlane::of(eye, discs(eye, 0)), kHalf));
}

TEST(RowPlaneTest, ShowsEachThingWhereItWas) {
    const Vector3 eye{0.2F, 1.5F, -0.4F};
    const auto all = discs(eye, 30);
    const auto row = RowPlane::of(eye, all);
    ASSERT_EQ(row.spots.size(), all.size());
    for (std::size_t i = 0; i < all.size(); ++i) {
        const auto there = row.ahead + row.right * row.spots[i].right + row.up * row.spots[i].up;
        const auto length = std::sqrt(there.x * there.x + there.y * there.y + there.z * there.z);
        EXPECT_NEAR(eye.x + there.x / length * 1.75F, all[i].centre.x(), 1e-4F);
        EXPECT_NEAR(eye.y + there.y / length * 1.75F, all[i].centre.y(), 1e-4F);
        EXPECT_NEAR(eye.z + there.z / length * 1.75F, all[i].centre.z(), 1e-4F);
    }
    EXPECT_LT(row.spots.front().right, 0);
    EXPECT_GT(row.up.y, 0.9F);
}

}  // namespace
}  // namespace vw::client
