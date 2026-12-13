#include <VWPhysics/Contacts/ShapeTouch.hpp>
#include <VWPhysics/Registry/Catalogue.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <random>

namespace vw::physics {
namespace {

constexpr ShapeId kBoxOfPoints{1};
constexpr float kMargin = 0.02F;

/// A box made out of its corners has to touch everything as a box does.
class HullTouchTest : public testing::Test {
protected:
    HullTouchTest() {
        std::array<Real3, 8> corners;
        for (std::size_t i = 0; i < corners.size(); ++i) {
            corners[i] = {(i & 1U) != 0 ? kHalf.x : -kHalf.x, (i & 2U) != 0 ? kHalf.y : -kHalf.y,
                          (i & 4U) != 0 ? kHalf.z : -kHalf.z};
        }
        EXPECT_EQ(catalogue_.add(kBoxOfPoints, corners), Refusal::None);
        hull_ = *catalogue_.find(kBoxOfPoints);
    }

    struct Found {
        bool touches = false;
        Manifold manifold;
        float deepest = 1.0F;
    };
    [[nodiscard]] Found look(const Shape& a, const Shape& b, const Real3& offset,
                             const Turn& turn_b) const {
        Found found;
        found.manifold.offset = offset;
        found.touches =
            ShapeTouch::find(a, {}, b, turn_b, catalogue_.hulls(), kMargin, found.manifold);
        for (std::uint32_t i = 0; i < found.manifold.count; ++i) {
            found.deepest = std::min(found.deepest, found.manifold.points[i].gap);
        }
        return found;
    }

    void expect_alike(const Shape& other) const {
        std::mt19937 random{7};
        std::uniform_real_distribution<float> any{-1.0F, 1.0F};
        int touching = 0;
        for (int i = 0; i < 2000; ++i) {
            const Real3 offset{any(random), any(random) * 1.5F, any(random)};
            const auto turn =
                Turn{any(random), any(random), any(random), any(random) + 1.5F}.normalized();
            const auto box = look(Shape::box(kHalf), other, offset, turn);
            const auto hull = look(hull_, other, offset, turn);
            ASSERT_EQ(box.touches, hull.touches) << i;
            if (box.touches) {
                ++touching;
                EXPECT_NEAR(box.deepest, hull.deepest, 0.003F) << i;
            }
        }
        EXPECT_GT(touching, 300);
    }

    static constexpr Real3 kHalf{0.5F, 0.3F, 0.4F};
    Catalogue catalogue_;
    Shape hull_;
};

TEST_F(HullTouchTest, ABallSeesABox) { expect_alike(Shape::ball(0.3F)); }
TEST_F(HullTouchTest, ACapsuleSeesABox) { expect_alike(Shape::capsule(0.4F, 0.2F)); }
TEST_F(HullTouchTest, ABoxSeesABox) { expect_alike(Shape::box({0.3F, 0.5F, 0.2F})); }
TEST_F(HullTouchTest, AHullSeesABox) { expect_alike(hull_); }

TEST_F(HullTouchTest, AHullLiesOnItsSideWithFourPoints) {
    const auto found = look(hull_, hull_, {0.1F, 0.59F, 0.1F}, {});
    ASSERT_TRUE(found.touches);
    EXPECT_NEAR(found.manifold.normal.y, 1.0F, 1.0e-4F);
    EXPECT_EQ(found.manifold.count, 4U);
    EXPECT_NEAR(found.deepest, -0.01F, 1.0e-4F);
}

}  // namespace
}  // namespace vw::physics
