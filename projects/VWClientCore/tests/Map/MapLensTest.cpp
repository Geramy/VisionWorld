#include <VWClientCore/Map/MapLens.hpp>

#include "../Land/HillyLand.hpp"

#include <VWClientCore/World/Scene.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <numbers>

namespace vw::client {
namespace {

constexpr float kDegree = std::numbers::pi_v<float> / 180.0F;

TEST(MapLensTest, NorthIsUpForSomeoneWhoFacesNorth) {
    const MapLens lens{{10, 20}, 0, 100};
    const auto north = lens.to_map({10, -80});
    EXPECT_NEAR(north.right, 0, 1e-6F);
    EXPECT_NEAR(north.up, 1, 1e-6F);
    const auto east = lens.to_map({110, 20});
    EXPECT_NEAR(east.right, 1, 1e-6F);
    EXPECT_NEAR(east.up, 0, 1e-6F);
}

TEST(MapLensTest, WhatTheHeadFacesIsUp) {
    for (const auto degrees : {-170.0F, -90.0F, -30.0F, 0.0F, 45.0F, 90.0F, 180.0F}) {
        const auto yaw = degrees * kDegree;
        const MapLens lens{{-700, 300}, yaw, 50};
        const auto ahead = lens.to_map({-700 - 25 * std::sin(yaw), 300 - 25 * std::cos(yaw)});
        EXPECT_NEAR(ahead.right, 0, 1e-5F) << degrees;
        EXPECT_NEAR(ahead.up, 0.5F, 1e-5F) << degrees;
        const auto to_the_right = lens.to_map({-700 + 25 * std::cos(yaw), 300 - 25 * std::sin(yaw)});
        EXPECT_NEAR(to_the_right.right, 0.5F, 1e-5F) << degrees;
    }
}

TEST(MapLensTest, NorthMovesToTheRightWhenTheHeadTurnsLeft) {
    const MapLens lens{{0, 0}, 90 * kDegree, 100};
    EXPECT_NEAR(lens.north().right, 1, 1e-6F);
    EXPECT_NEAR(lens.north().up, 0, 1e-6F);
    const auto far_north = lens.to_map({0, -100});
    EXPECT_NEAR(far_north.right, lens.north().right, 1e-6F);
    EXPECT_NEAR(far_north.up, lens.north().up, 1e-6F);
}

TEST(MapLensTest, GoesToTheWorldAndBack) {
    for (const auto yaw : {-2.5F, 0.0F, 0.4F, 3.0F}) {
        const MapLens lens{{-1300.5F, 2047.0F}, yaw, 160};
        for (const MapPoint point : {MapPoint{0, 0}, MapPoint{0.3F, -0.8F}, MapPoint{-1, 0.1F}}) {
            const auto back = lens.to_map(lens.to_world(point));
            EXPECT_NEAR(back.right, point.right, 1e-5F);
            EXPECT_NEAR(back.up, point.up, 1e-5F);
        }
    }
}

/// The map and the ground use the same metres in the same scene, so a step from one piece of
/// land to the next is as long as any other.
TEST(MapLensTest, ShowsTheLandThatIsThere) {
    const auto land = HillyLand::chunks(2, 2);
    const auto place_in = [](const globe::PieceId& piece, double column, double row) {
        return position_of(globe::Place::above(piece.direction_at({column, row}), 0.0));
    };
    const Scene scene{place_in(HillyLand::piece(1, 1), 3.0, 2.0)};
    const MapLens lens{{0, 0}, 0.7F, 40};
    for (const auto& place : {place_in(HillyLand::piece(1, 1), 9.0, 12.0),
                              place_in(HillyLand::piece(0, 0), 110.0, 121.0),
                              place_in(HillyLand::piece(1, 0), 2.0, 125.0)}) {
        const auto in_scene = scene.from(place);
        const auto seen = lens.to_world(lens.to_map({in_scene.x(), in_scene.z()}));
        EXPECT_NEAR(seen.x, in_scene.x(), 1e-3F);
        EXPECT_NEAR(seen.z, in_scene.z(), 1e-3F);
        const auto height = land.height_at(scene.at({seen.x, 0, seen.z}));
        ASSERT_TRUE(height);
        EXPECT_NEAR(*height, *land.height_at(place), 0.05F);
    }
}

}  // namespace
}  // namespace vw::client
