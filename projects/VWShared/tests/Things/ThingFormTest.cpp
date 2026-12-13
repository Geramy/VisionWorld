#include <VWShared/Things/ThingForm.hpp>

#include <gtest/gtest.h>

namespace vw::things {
namespace {

TEST(ThingFormTest, KnowsItsShapesAndMaterials) {
    for (const auto& shape : kShapes) {
        for (const auto& material : kMaterials) {
            const ThingForm form{.shape = shape.shape, .material = material.material};
            EXPECT_TRUE(form.is_valid()) << shape.name << " of " << material.name;
            EXPECT_GT(form.triangles(), 0U);
        }
    }
    EXPECT_FALSE((ThingForm{.shape = Shape{}}.is_valid()));
    EXPECT_FALSE((ThingForm{.material = Material{200}}.is_valid()));
    EXPECT_FALSE((ThingForm{.color = 0x1'00'00'00}.is_valid()));
}

TEST(ThingFormTest, RoundShapesStayRound) {
    const ThingSize long_one{100, 2'000, 300};

    EXPECT_EQ(fitted(Shape::Box, long_one), long_one);
    EXPECT_EQ(fitted(Shape::Ball, long_one), ThingSize::cube(2'000));
    EXPECT_EQ(fitted(Shape::Cylinder, long_one), (ThingSize{300, 2'000, 300}));
    EXPECT_FALSE((ThingForm{.shape = Shape::Cone, .size = long_one}.is_valid()));
}

TEST(ThingFormTest, NothingIsTooSmallOrTooLarge) {
    EXPECT_EQ(fitted(Shape::Box, {1, -5, 900'000}),
              (ThingSize{ThingSize::kSmallest, ThingSize::kSmallest, ThingSize::kLargest}));
    EXPECT_FALSE((ThingForm{.size = {9, 10, 10}}.is_valid()));
    EXPECT_FALSE((ThingForm{.size = {10, 10, 64'001}}.is_valid()));
}

TEST(ThingFormTest, WeighsWhatItsMaterialWeighs) {
    EXPECT_FLOAT_EQ((ThingForm{.material = Material::Stone}.kilograms()), 2'400.0F);
    EXPECT_NEAR((ThingForm{.shape = Shape::Ball, .material = Material::Rubber,
                           .size = ThingSize::cube(200)}
                     .kilograms()),
                4.6F, 0.1F);
}

}  // namespace
}  // namespace vw::things
