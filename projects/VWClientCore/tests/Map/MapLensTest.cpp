#include <VWClientCore/Map/MapLens.hpp>

#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Terrain/TerrainMap.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <memory>
#include <numbers>
#include <utility>
#include <vector>

namespace vw::client {
namespace {

constexpr float kDegree = std::numbers::pi_v<float> / 180.0F;

/// Waves that go on across the edges of chunks.
std::shared_ptr<const TerrainChunk> wavy_chunk(const TerrainChunkId& id) {
    std::vector<std::int32_t> heights;
    for (std::size_t i = 0; i < TerrainChunk::kSampleCount; ++i) {
        const auto x = id.x * TerrainChunkId::kSizeMetres +
                       static_cast<std::int64_t>(i % TerrainChunk::kSamplesPerSide);
        const auto z = id.z * TerrainChunkId::kSizeMetres +
                       static_cast<std::int64_t>(i / TerrainChunk::kSamplesPerSide);
        heights.push_back(static_cast<std::int32_t>(
            2000.0 * std::sin(static_cast<double>(x) * 0.07) * std::cos(static_cast<double>(z) * 0.05)));
    }
    return std::make_shared<const TerrainChunk>(id, 1, std::move(heights));
}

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

/// The map and the ground use the same metres from the same origin, so a step across
/// a sector's border, also into negative ones, is as long as any other.
TEST(MapLensTest, ShowsTheSameLandAcrossSectorBorders) {
    const wire::WorldPosition origin{-1, 0, wire::Vec3{1020, 0, 3}};
    TerrainMap land;
    for (const auto id : {TerrainChunkId{-1, 0}, TerrainChunkId{0, 0}, TerrainChunkId{-1, -1},
                          TerrainChunkId{0, -1}}) {
        land.put(wavy_chunk(id));
    }
    const MapLens lens{{0, 0}, 0.7F, 40};
    for (const wire::WorldPosition place : {wire::WorldPosition{0, 0, wire::Vec3{9, 0, 12}},
                                            wire::WorldPosition{-1, -1, wire::Vec3{1000, 0, 1015}},
                                            wire::WorldPosition{0, -1, wire::Vec3{2, 0, 1021}}}) {
        const auto offset = offset_between(origin, place);
        const auto seen = lens.to_world(lens.to_map({offset.x(), offset.z()}));
        EXPECT_NEAR(seen.x, offset.x(), 1e-3F);
        EXPECT_NEAR(seen.z, offset.z(), 1e-3F);
        const auto height = land.height_at(moved_by(origin, {seen.x, 0, seen.z}));
        ASSERT_TRUE(height);
        EXPECT_NEAR(*height, *land.height_at(place), 0.05F);
    }
}

}  // namespace
}  // namespace vw::client
