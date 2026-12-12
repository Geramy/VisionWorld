#include <VWClientCore/View/RoundTarget.hpp>

#include <gtest/gtest.h>

#include <cmath>

namespace vw::client {
namespace {

/// 2 m ahead at eye height, half a metre in radius, facing the player.
const RoundTarget kAhead{.centre = {0, 1.6F, -2}, .right = {0.5F, 0, 0}, .up = {0, 0.5F, 0}};

Ray look_at(float x, float y, float z) {
    const auto length = std::sqrt(x * x + (y - 1.6F) * (y - 1.6F) + z * z);
    return {{0, 1.6F, 0}, {x / length, (y - 1.6F) / length, z / length}};
}

TEST(RoundTargetTest, TellsWhereSomeoneLooks) {
    const auto spot = kAhead.hit(look_at(0.25F, 1.5F, -2));
    ASSERT_TRUE(spot);
    EXPECT_NEAR(spot->right, 0.5F, 1e-5F);
    EXPECT_NEAR(spot->up, -0.2F, 1e-5F);
}

TEST(RoundTargetTest, IsRoundAndNotSquare) {
    EXPECT_TRUE(kAhead.hit(look_at(0.49F, 1.6F, -2)));
    EXPECT_FALSE(kAhead.hit(look_at(0.45F, 2.05F, -2)));
}

TEST(RoundTargetTest, AMarginForgivesANearMiss) {
    EXPECT_FALSE(kAhead.hit(look_at(0.52F, 1.6F, -2)));
    EXPECT_TRUE(kAhead.hit(look_at(0.52F, 1.6F, -2), 0.1F));
}

TEST(RoundTargetTest, IsNotHitFromBehindOrWhenItLiesBehind) {
    EXPECT_FALSE(kAhead.hit(Ray{{0, 1.6F, 0}, {0, 0, 1}}));
    EXPECT_FALSE(kAhead.hit(Ray{{0, 1.6F, -4}, {0, 0, 1}}));
    EXPECT_FALSE(kAhead.hit(Ray{{0, 1.6F, 0}, {1, 0, 0}}));
}

}  // namespace
}  // namespace vw::client
