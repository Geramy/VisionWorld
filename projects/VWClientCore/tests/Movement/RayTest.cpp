#include <VWClientCore/Movement/HeldPinches.hpp>

#include <gtest/gtest.h>

#include <numbers>

namespace vw::client {
namespace {

TEST(RayTest, AimedFromTheMiddleOfTheView) {
    constexpr float pi = std::numbers::pi_v<float>;
    const auto aim = Ray::ahead_of(
        {.x = 1.0F, .y = 1.5F, .z = 2.0F, .yaw = pi / 2.0F, .pitch = pi / 6.0F});
    EXPECT_FLOAT_EQ(aim.origin.x(), 1.0F);
    EXPECT_FLOAT_EQ(aim.origin.y(), 1.5F);
    EXPECT_FLOAT_EQ(aim.origin.z(), 2.0F);
    EXPECT_NEAR(aim.direction.x(), -0.8660254F, 1e-6F);
    EXPECT_NEAR(aim.direction.y(), 0.5F, 1e-6F);
    EXPECT_NEAR(aim.direction.z(), 0.0F, 1e-6F);
}

TEST(RayTest, BeginsWhereItPassesTheEyes) {
    const HeadPose head{.x = 1.0F, .y = 1.5F, .z = 2.0F};
    const Ray far{{1.25F, 1.0F - 300.0F, 2.0F - 400.0F}, {0, -0.6F, -0.8F}};
    const auto ray = far.from_eyes(head);
    EXPECT_NEAR(far.metres_ahead_of(head), 500.3F, 0.01F);
    EXPECT_NEAR(ray.metres_ahead_of(head), 0.0F, 0.001F);
    EXPECT_FLOAT_EQ(ray.origin.x(), 1.25F) << "the same line";
    EXPECT_FLOAT_EQ(ray.direction.y(), -0.6F);
}

TEST(RayTest, StaysWhereItBeginsAtTheEyes) {
    const HeadPose head{.y = 1.5F};
    const HeldPinches held{.walking = Pinch{.number = 1, .ray = Ray{{0.03F, 1.5F, 0}, {0, 0, -1}}}, .other = {}};
    const auto seen = held.from_eyes(head);
    ASSERT_TRUE(seen.walking && seen.walking->ray);
    EXPECT_FLOAT_EQ(seen.walking->ray->origin.x(), 0.03F);
    EXPECT_FLOAT_EQ(seen.walking->ray_began_ahead, 0.0F);
    EXPECT_FALSE(seen.other);
}

}  // namespace
}  // namespace vw::client
