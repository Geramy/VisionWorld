#include <VWShared/Things/Footprint.hpp>

#include <gtest/gtest.h>

#include <numbers>

namespace vw::things {
namespace {

constexpr float kEighthTurn = std::numbers::pi_v<float> / 4.0F;

ThingPose standing_at(float x, float z, float turned = 0.0F) {
    return {.place = ThingPlace::at({x, 10.0F, z}), .turn = ThingTurn::about_up(turned)};
}

TEST(FootprintTest, IsTheBoxOfAThingThatIsNotTurned) {
    const auto footprint = Footprint::of({.size = {4'000, 2'000, 6'000}}, standing_at(8.0F, 24.0F));

    EXPECT_FLOAT_EQ(footprint.low.x, 6.0F);
    EXPECT_FLOAT_EQ(footprint.high.x, 10.0F);
    EXPECT_FLOAT_EQ(footprint.low.y, 9.0F);
    EXPECT_FLOAT_EQ(footprint.high.y, 11.0F);
    EXPECT_FLOAT_EQ(footprint.low.z, 21.0F);
    EXPECT_FLOAT_EQ(footprint.high.z, 27.0F);
}

TEST(FootprintTest, ReachesFurtherWhenTurned) {
    const auto footprint =
        Footprint::of({.size = {2'000, 1'000, 2'000}}, standing_at(100.0F, 100.0F, kEighthTurn));

    EXPECT_NEAR(footprint.high.x - 100.0F, std::numbers::sqrt2_v<float>, 1.0e-3F);
    EXPECT_NEAR(footprint.high.y - 10.0F, 0.5F, 1.0e-3F);
}

TEST(FootprintTest, NamesTheTilesUnderIt) {
    const ThingForm form{.size = {16'000, 1'000, 16'000}};
    const auto fits = Footprint::of(form, standing_at(24.0F, 8.0F));
    const auto reaches_over = Footprint::of(form, standing_at(25.0F, 8.0F));
    const auto on_a_corner = Footprint::of({}, standing_at(16.0F, 16.0F));

    EXPECT_EQ(fits.low_tile(), (land::Tile{1, 0}));
    EXPECT_EQ(fits.high_tile(), (land::Tile{1, 0}));
    EXPECT_EQ(reaches_over.high_tile(), (land::Tile{2, 0}));
    EXPECT_EQ(on_a_corner.low_tile(), (land::Tile{0, 0}));
    EXPECT_EQ(on_a_corner.high_tile(), (land::Tile{1, 1}));
}

TEST(FootprintTest, KnowsWhenItReachesOverTheEdgeOfTheCity) {
    EXPECT_TRUE(Footprint::of({}, standing_at(0.5F, 1'023.5F)).is_inside_city());
    EXPECT_FALSE(Footprint::of({}, standing_at(0.4F, 100.0F)).is_inside_city());
    EXPECT_FALSE(Footprint::of({}, standing_at(0.5F, 100.0F, kEighthTurn)).is_inside_city());
}

}  // namespace
}  // namespace vw::things
