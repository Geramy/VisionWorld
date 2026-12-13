#include <VWPhysics/Contacts/ShapeTouch.hpp>
#include <VWPhysics/Queries/ShapeRay.hpp>
#include <VWPhysics/Registry/Catalogue.hpp>

#include <gtest/gtest.h>

#include <array>
#include <random>

namespace vw::physics {
namespace {

constexpr ShapeId kRoof{1};

class ShapeRayTest : public testing::Test {
protected:
    ShapeRayTest() {
        const std::array<Real3, 6> roof{{{-0.5F, 0.0F, -0.6F}, {0.5F, 0.0F, -0.6F},
                                         {0.0F, 0.8F, -0.6F}, {-0.5F, 0.0F, 0.6F},
                                         {0.5F, 0.0F, 0.6F}, {0.0F, 0.8F, 0.6F}}};
        EXPECT_EQ(catalogue_.add(kRoof, roof), Refusal::None);
    }

    /// Whether the middle of a tiny ball there would be in the shape, found in another way than by rays.
    [[nodiscard]] bool is_inside(const Shape& shape, const Turn& turn, const Real3& point) const {
        constexpr float kTiny = 0.0005F;
        Manifold touch;
        touch.offset = point;
        return ShapeTouch::find(shape, turn, Shape::ball(kTiny), {}, catalogue_.hulls(), 0.0F,
                                touch) &&
               touch.points[0].gap < -kTiny;
    }

    /// Compares rays from all around with many small steps along each.
    void expect_first_point(const Shape& shape) const {
        std::mt19937 random{3};
        std::uniform_real_distribution<float> any{-1.0F, 1.0F};
        constexpr int kSteps = 1000;
        int hits = 0;
        for (int i = 0; i < 400; ++i) {
            const auto turn =
                Turn{any(random), any(random), any(random), any(random) + 1.5F}.normalized();
            const auto from = Real3{any(random), any(random), any(random)}.normalized() * 1.6F;
            const Real3 aim{any(random) * 0.5F, any(random) * 0.5F, any(random) * 0.5F};
            const Ray ray{from, (aim - from) * 1.5F};
            const auto hit = ShapeRay::cast(shape, catalogue_.hulls(), turn, ray);
            int first = 0;
            while (first <= kSteps &&
                   !is_inside(shape, turn, from + ray.way * (static_cast<float>(first) / kSteps))) {
                ++first;
            }
            if (!hit) {
                EXPECT_GT(first, kSteps) << i;
                continue;
            }
            ++hits;
            const auto deeper = from + ray.way * (hit->part + 0.002F);
            if (is_inside(shape, turn, deeper)) {
                EXPECT_NEAR(hit->part, static_cast<float>(first) / kSteps, 0.003F) << i;
            }
            EXPECT_LT(hit->normal.dot(ray.way), 0.0F);
            EXPECT_NEAR(hit->normal.length(), 1.0F, 1.0e-4F);
        }
        EXPECT_GT(hits, 150);
    }

    Catalogue catalogue_;
};

TEST_F(ShapeRayTest, FindsWhereABallBegins) { expect_first_point(Shape::ball(0.6F)); }
TEST_F(ShapeRayTest, FindsWhereABoxBegins) { expect_first_point(Shape::box({0.5F, 0.3F, 0.7F})); }
TEST_F(ShapeRayTest, FindsWhereACapsuleBegins) { expect_first_point(Shape::capsule(0.5F, 0.3F)); }
TEST_F(ShapeRayTest, FindsWhereAHullBegins) { expect_first_point(*catalogue_.find(kRoof)); }

TEST_F(ShapeRayTest, NothingIsHitFromInside) {
    const Ray ray{{0.1F, 0.1F, 0.1F}, {0.0F, 2.0F, 0.0F}};
    for (const auto& shape : {Shape::ball(0.5F), Shape::box({0.5F, 0.5F, 0.5F}),
                              Shape::capsule(0.5F, 0.3F), *catalogue_.find(kRoof)}) {
        EXPECT_FALSE(ShapeRay::cast(shape, catalogue_.hulls(), {}, ray));
    }
}

}  // namespace
}  // namespace vw::physics
