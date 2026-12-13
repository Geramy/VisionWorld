#include <VWLoose/Things/PlacedShapes.hpp>

#include <VWPhysics/Core/Moving.hpp>
#include <VWPhysics/Queries/ShapeRay.hpp>
#include <VWShared/Globe/Place.hpp>
#include <VWShared/Things/ThingTurn.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <optional>

namespace vw::loose {
namespace {

using physics::Real3;
using things::Shape;

class PlacedShapesTest : public testing::Test {
protected:
    static constexpr float kFrom = 100.0F;

    /// Turned a quarter about the upright axis, so that x is where -z was.
    void put(const things::ThingForm& form, bool is_turned = false) {
        const auto solid = shapes_.solid(world_, form);
        ASSERT_TRUE(solid);
        const auto turn =
            is_turned ? things::ThingTurn::about_up(1.5707963F).rotation() : avatar::Rotation{};
        ASSERT_EQ(world_.put(solid->at({physics::BodyId{0}, PlacedShapes::kBuilt}, middle_,
                                       {turn.x, turn.y, turn.z, turn.w})),
                  physics::Refusal::None);
    }
    /// How far from the middle a ray meets it that comes from outside along `way`.
    [[nodiscard]] std::optional<float> met(const Real3& way, const Real3& aside = {}) const {
        std::optional<float> metres;
        world_.each_near(physics::Bounds::around(middle_, {kFrom, kFrom, kFrom}, {kFrom, kFrom, kFrom}),
                         [&](const physics::Body& body, const physics::Stand& stand) {
                             const auto off = Real3::from(middle_ - stand.place);
                             const physics::Ray ray{off + aside - way * kFrom, way * (2.0F * kFrom)};
                             const auto hit = physics::ShapeRay::cast(
                                 body.shape, world_.hulls(), stand.turn, ray);
                             metres = hit ? std::optional{kFrom * (1.0F - 2.0F * hit->part)} : std::nullopt;
                         });
        return metres;
    }

    [[nodiscard]] static physics::Catalogue catalogue() {
        physics::Catalogue all;
        PlacedShapes::add_to(all);
        return all;
    }

    globe::Place middle_ = globe::Place::at({40.0, globe::Ball::kRadiusMetres + 3.0, -7.0});
    physics::WorldState world_{catalogue(), physics::Settings{}};
    PlacedShapes shapes_;
};

constexpr Real3 kDown{0.0F, -1.0F, 0.0F};
constexpr Real3 kUp{0.0F, 1.0F, 0.0F};
constexpr Real3 kRight{1.0F, 0.0F, 0.0F};
constexpr Real3 kBack{0.0F, 0.0F, 1.0F};

TEST_F(PlacedShapesTest, ABoxIsAsLargeAsItWasBuilt) {
    put({.shape = Shape::Box, .size = {64'000, 3'000, 200}});
    EXPECT_NEAR(*met(kRight), 32.0F, 0.001F);
    EXPECT_NEAR(*met(kDown), 1.5F, 0.001F);
    EXPECT_NEAR(*met(kBack), 0.1F, 0.001F);
    EXPECT_FALSE(met(kBack, {32.1F, 0.0F, 0.0F}));
}

TEST_F(PlacedShapesTest, ACylinderIsRound) {
    put({.shape = Shape::Cylinder, .size = {4'000, 6'000, 4'000}});
    EXPECT_NEAR(*met(kDown), 3.0F, 0.001F);
    for (int i = 0; i < 48; ++i) {
        const auto angle = 0.131F * static_cast<float>(i);
        EXPECT_NEAR(*met({std::cos(angle), 0.0F, std::sin(angle)}), 2.0F, 0.036F) << i;
    }
}

TEST_F(PlacedShapesTest, AConeStandsOnItsRoundSide) {
    put({.shape = Shape::Cone, .size = {4'000, 6'000, 4'000}});
    EXPECT_NEAR(*met(kDown), 3.0F, 0.001F);
    EXPECT_NEAR(*met(kUp), 3.0F, 0.001F);
    EXPECT_NEAR(*met(kRight), 1.0F, 0.02F) << "half as wide at half its height";
}

TEST_F(PlacedShapesTest, ARampRisesFromItsFrontToItsBack) {
    put({.shape = Shape::Ramp, .size = {2'000, 3'000, 8'000}});
    EXPECT_NEAR(*met(kDown), 0.0F, 0.001F);
    EXPECT_NEAR(*met(kDown, {0.9F, 0.0F, 3.0F}), 1.125F, 0.001F);
    EXPECT_NEAR(*met(kDown, {-0.9F, 0.0F, -3.0F}), -1.125F, 0.001F);
    EXPECT_NEAR(*met(kUp, {0.0F, 0.0F, 3.0F}), 1.5F, 0.001F);
}

TEST_F(PlacedShapesTest, ARampTurnsWithItsCity) {
    put({.shape = Shape::Ramp, .size = {2'000, 3'000, 8'000}}, true);
    // What was at +z is at +x.
    EXPECT_NEAR(*met(kDown, {3.0F, 0.0F, 0.0F}), 1.125F, 0.001F);
    EXPECT_NEAR(*met(kDown, {-3.0F, 0.0F, 0.9F}), -1.125F, 0.001F);
}

TEST_F(PlacedShapesTest, MakesAHullForEachSizeOnce) {
    for (const auto shape : {Shape::Ramp, Shape::Cone, Shape::Ramp, Shape::Ball, Shape::Box}) {
        EXPECT_TRUE(shapes_.solid(world_, {.shape = shape, .size = things::ThingSize::cube(2'000)}));
    }
    EXPECT_EQ(shapes_.hulls(), 2U);
    EXPECT_TRUE(shapes_.solid(world_, {.shape = Shape::Cone, .size = {10, 10, 10}}));
    EXPECT_TRUE(shapes_.solid(
        world_, {.shape = Shape::Cylinder, .size = things::ThingSize::cube(things::ThingSize::kLargest)}));
    EXPECT_EQ(shapes_.hulls(), 4U);
}

}  // namespace
}  // namespace vw::loose
