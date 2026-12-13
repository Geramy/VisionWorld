#include <VWClientCore/Land/LandGround.hpp>
#include <VWClientCore/Land/LandSnapshot.hpp>

#include "HillyLand.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

namespace vw::client {
namespace {

/// So many cells from the corner of the first piece.
wire::WorldPosition place_in(double column, double row) {
    return position_of(globe::Place::above(HillyLand::piece(0, 0).direction_at({column, row}), 0.0));
}

TEST(LandGroundTest, CountsFromWhereTheSceneBeginsAndHeightsAsInTheWorld) {
    const Scene scene{place_in(100, 50)};
    const auto land = HillyLand::chunks(2, 1);
    const LandGround ground{land, scene};
    // Across the edge of the chunk.
    for (const auto column : {110.4, 127.9, 128.0, 128.1, 160.0}) {
        const auto place = place_in(column, 45.5);
        const auto expected = land.height_at(place);
        ASSERT_TRUE(expected) << column;
        // The planet bends away below the scene, by 1.3 mm at 60 m.
        const auto in_scene = scene.from(at_height(place, *expected));
        const auto found = ground.at(in_scene.x(), in_scene.z());
        ASSERT_TRUE(found.is_known) << column;
        EXPECT_NEAR(found.height, in_scene.y(), 1e-4F) << column;
    }
    EXPECT_FLOAT_EQ(ground.sea_level(), kSeaLevelMetres);
}

TEST(LandGroundTest, KnowsWhichWayItClimbs) {
    const auto land = HillyLand::chunks(2, 1);
    const LandGround ground{land, Scene{place_in(64, 64)}};
    const auto here = ground.at(10.0F, 10.0F);
    ASSERT_TRUE(here.is_known);
    EXPECT_GT(std::hypot(here.rise_x, here.rise_z), 0.1F) << "nothing to find out on level land";
    EXPECT_NEAR(here.rise_x, (ground.at(11, 10).height - ground.at(9, 10).height) / 2, 1e-3F);
    EXPECT_NEAR(here.rise_z, (ground.at(10, 11).height - ground.at(10, 9).height) / 2, 1e-3F);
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

TEST(LandGroundTest, KeepingAreasChangesNothing) {
    // With a river whose water stands at another height at each of its points.
    auto land = HillyLand::chunks(2, 2);
    const auto dry = land.find(HillyLand::piece(1, 0));
    land.put(std::make_shared<const TerrainChunk>(dry->id(), 2, std::vector(dry->heights().begin(), dry->heights().end()),
                                                  HillyLand::river()));
    const auto near_middle = place_in(130, 120);
    // Also where up in the scene and up on the ground are not the same any more.
    for (const auto& begins : {near_middle, moved_by(near_middle, {300, 0, -2'000})}) {
        const Scene scene{begins};
        const LandGround slow{land, scene};
        LandGround fast{land, scene};
        fast.keep_areas();
        const auto middle = scene.from(near_middle);
        int known = 0;
        float steepest = 0.0F;
        for (int i = 0; i < 40'000; ++i) {
            // Comes back to old areas, and to others that share their place.
            const auto x = middle.x() + static_cast<float>(i * 7'919 % 30'011) / 100.0F - 150.0F;
            const auto z = middle.z() + static_cast<float>(i * 6'007 % 30'013) / 100.0F - 150.0F;
            const auto expected = slow.at(x, z);
            const auto found = fast.at(x, z);
            ASSERT_EQ(found.is_known, expected.is_known) << x << " " << z;
            const auto water = slow.water_at(x, z);
            EXPECT_NEAR(fast.water_at(x, z), water, 0.002F) << x << " " << z;
            if (expected.is_known) {
                ++known;
                steepest = std::max(steepest, std::abs(expected.rise_x));
                EXPECT_NEAR(found.height, expected.height, 0.002F) << x << " " << z;
                EXPECT_NEAR(found.rise_x, expected.rise_x, 0.002F) << x << " " << z;
                EXPECT_NEAR(found.rise_z, expected.rise_z, 0.002F) << x << " " << z;
            }
        }
        EXPECT_GT(known, 10'000);
        EXPECT_GT(steepest, 1.0F);
    }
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
