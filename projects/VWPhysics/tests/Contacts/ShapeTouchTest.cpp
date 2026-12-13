#include <VWPhysics/Contacts/ShapeTouch.hpp>

#include <gtest/gtest.h>

#include <algorithm>

namespace vw::physics {
namespace {

constexpr float kMargin = 0.02F;

const Shape kBox = Shape::box({0.5F, 0.5F, 0.5F});
const Shape kBall = Shape::ball(0.5F);
const Shape kCapsule = Shape::capsule(0.5F, 0.3F);

struct Found {
    bool touches = false;
    Manifold manifold;
};

[[nodiscard]] Found look(const Shape& a, const Shape& b, const Real3& offset, const Turn& turn_b = {}) {
    Found found;
    found.manifold.offset = offset;
    found.touches = ShapeTouch::find(a, {}, b, turn_b, {}, kMargin, found.manifold);
    return found;
}

[[nodiscard]] float deepest(const Manifold& manifold) {
    float gap = 1.0F;
    for (std::uint32_t i = 0; i < manifold.count; ++i) {
        gap = std::min(gap, manifold.points[i].gap);
    }
    return gap;
}

void expect_up(const Found& found, float gap, std::uint32_t points) {
    ASSERT_TRUE(found.touches);
    EXPECT_NEAR(found.manifold.normal.y, 1.0F, 1.0e-5F);
    EXPECT_NEAR(deepest(found.manifold), gap, 1.0e-5F);
    EXPECT_EQ(found.manifold.count, points);
}

TEST(ShapeTouchTest, ABoxOnABoxTouchesWithFourCorners) {
    expect_up(look(kBox, kBox, {0.1F, 0.99F, 0.2F}), -0.01F, 4);
    expect_up(look(kBox, kBox, {0.1F, 1.01F, 0.2F}), 0.01F, 4);
    EXPECT_FALSE(look(kBox, kBox, {0.1F, 1.03F, 0.2F}).touches);
}

TEST(ShapeTouchTest, RoundThingsTouchWithOnePoint) {
    expect_up(look(kBall, kBall, {0.0F, 0.99F, 0.0F}), -0.01F, 1);
    expect_up(look(kBox, kBall, {0.2F, 0.99F, 0.1F}), -0.01F, 1);
    expect_up(look(kCapsule, kBall, {0.0F, 1.29F, 0.0F}), -0.01F, 1);
    EXPECT_FALSE(look(kBall, kBall, {0.0F, 1.03F, 0.0F}).touches);
}

TEST(ShapeTouchTest, ABallUnderABoxIsPushedDown) {
    const auto found = look(kBall, kBox, {0.1F, 0.99F, 0.0F});
    expect_up(found, -0.01F, 1);
}

TEST(ShapeTouchTest, ALyingCapsuleTouchesWithTwoPoints) {
    const auto lying = Turn{0.0F, 0.0F, 0.70710678F, 0.70710678F};
    expect_up(look(kBox, kCapsule, {0.0F, 0.79F, 0.0F}, lying), -0.01F, 2);
    const Shape log = Shape::capsule(0.5F, 0.3F);
    Found found;
    found.manifold.offset = {0.1F, 0.59F, 0.0F};
    found.touches = ShapeTouch::find(log, lying, log, lying, {}, kMargin, found.manifold);
    expect_up(found, -0.01F, 2);
}

TEST(ShapeTouchTest, ABallDeepInABoxComesOutTheShortestWay) {
    const auto found = look(kBox, kBall, {0.1F, 0.4F, 0.0F});
    ASSERT_TRUE(found.touches);
    EXPECT_NEAR(found.manifold.normal.y, 1.0F, 1.0e-5F);
    EXPECT_NEAR(deepest(found.manifold), -0.6F, 1.0e-4F);
}

TEST(ShapeTouchTest, EdgesMeetInOnePoint) {
    // Two boxes turned by 45 degrees about different axes.
    const auto a = Turn{0.38268343F, 0.0F, 0.0F, 0.92387953F};
    const auto b = Turn{0.0F, 0.0F, 0.38268343F, 0.92387953F};
    Found found;
    found.manifold.offset = {0.0F, 1.41F, 0.0F};
    found.touches = ShapeTouch::find(kBox, a, kBox, b, {}, kMargin, found.manifold);
    expect_up(found, 1.41F - 1.41421356F, 1);
}

}  // namespace
}  // namespace vw::physics
