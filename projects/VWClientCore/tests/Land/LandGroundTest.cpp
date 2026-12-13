#include "../World/Cities.hpp"

#include <VWClientCore/Land/LandGround.hpp>
#include <VWClientCore/Land/LandSnapshot.hpp>

#include "HillyLand.hpp"

#include <gtest/gtest.h>

namespace vw::client {
namespace {

/// So many cells from the corner of the first piece.
wire::WorldPosition place_in(double column, double row) {
    return position_of(globe::Place::above(HillyLand::piece(0, 0).direction_at({column, row}), 0.0));
}

TEST(LandGroundTest, CountsFromWhereTheSceneBeginsAndHeightsAsInTheWorld) {
    const Scene scene{kCities.place(0, 0, {100, 3, 50})};
    const auto land = HillyLand::chunks(2, 1);
    const LandGround ground{land, scene};
    // Across the edge of the chunk.
    for (const auto x : {10.4F, 27.9F, 28.0F, 28.1F, 60.0F}) {
        const auto expected = land.height_at(kCities.place(0, 0, {100 + x, 0, 45.5F}));
        EXPECT_NEAR(ground.at(x, -4.5F).height, *expected, 1e-3F) << x;
    }
    EXPECT_FLOAT_EQ(ground.sea_level(), kSeaLevelMetres);
}

TEST(LandGroundTest, KnowsWhichWayItClimbs) {
    const auto land = HillyLand::chunks(2, 1);
    const LandGround ground{land, {}};
    const auto here = ground.at(60.0F, 60.0F);
    EXPECT_FLOAT_EQ(here.rise_x, (ground.at(61, 60).height - ground.at(59, 60).height) / 2);
    EXPECT_FLOAT_EQ(here.rise_z, (ground.at(60, 61).height - ground.at(60, 59).height) / 2);
}

TEST(LandGroundTest, TellsTheSameHeightWithoutTheSlope) {
    const auto land = HillyLand::chunks(1, 1);
    const LandGround ground{land, Scene{place_in(64, 64)}};
    int known = 0;
    for (float x = -80.0F; x < 80.0F; x += 7.3F) {
        const auto whole = ground.at(x, 0.4F * x);
        const auto height = ground.height_at(x, 0.4F * x);
        EXPECT_EQ(height.has_value(), whole.is_known) << x;
        EXPECT_FLOAT_EQ(height.value_or(whole.height), whole.height) << x;
        known += whole.is_known ? 1 : 0;
    }
    EXPECT_GT(known, 10);
    EXPECT_FALSE(LandGround{}.height_at(0, 0));
}

TEST(LandGroundTest, KnowsWhereNoLandHasArrived) {
    const auto land = HillyLand::chunks(1, 1);
    const Scene scene{place_in(64, 64)};
    const LandGround ground{land, scene};
    const auto is_known_at = [&](double column, double row) {
        const auto place = scene.from(place_in(column, row));
        return ground.at(place.x(), place.z()).is_known;
    };
    EXPECT_TRUE(is_known_at(127.9, 5.0));
    EXPECT_FALSE(is_known_at(128.1, 5.0));
    EXPECT_FALSE(LandGround{}.at(0, 0).is_known);
}

TEST(LandGroundTest, KnowsHowFarTheLandReaches) {
    const LandSnapshot land{.visit = 1, .chunks = HillyLand::chunks(1, 1)};
    EXPECT_TRUE(land.reaches(place_in(60, 60), 30.0F));
    EXPECT_FALSE(land.reaches(place_in(110, 60), 30.0F));
    EXPECT_FALSE(land.reaches(place_in(60, 10), 30.0F));
}

}  // namespace
}  // namespace vw::client
