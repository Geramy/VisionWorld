#include <VWClient/Performance/RouteLand.hpp>

#include <VWClient/Land/FarLandMaker.hpp>
#include <VWClient/Render/Upload.hpp>
#include <VWClient/Terrain/PreviewTerrain.hpp>
#include <VWClientCore/Land/FarSight.hpp>
#include <VWClientCore/Land/LandMesh.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

constexpr auto kMiddle = PreviewTerrain::kSizeMetres / 2;
const wire::WorldPosition kMiddleOfRoute{0, 0, wire::Vec3{kMiddle, 0.0F, kMiddle}};
constexpr auto kChunksPerSide = static_cast<std::int64_t>(PreviewTerrain::kSizeMetres) / TerrainChunkId::kSizeMetres;

std::shared_ptr<const TerrainChunk> make_chunk(TerrainChunkId id) {
    std::vector<std::int32_t> heights;
    heights.reserve(TerrainChunk::kSampleCount);
    for (std::size_t i = 0; i < TerrainChunk::kSampleCount; ++i) {
        const auto place = LandMesh::place_of(i);
        const auto x = static_cast<float>(id.x * TerrainChunkId::kSizeMetres) + static_cast<float>(place.x) - kMiddle;
        const auto z = static_cast<float>(id.z * TerrainChunkId::kSizeMetres) + static_cast<float>(place.z) - kMiddle;
        heights.push_back(static_cast<std::int32_t>(std::lround(PreviewTerrain::height_at(x, z) * 100.0F)));
    }
    return std::make_shared<const TerrainChunk>(id, 1, std::move(heights));
}

/// The near hills go on, and wider and higher ones rise behind them.
float far_height(float x, float z) {
    constexpr float kWider = 5.0F;
    constexpr float kHigher = 1.7F;
    const auto away = std::clamp((std::hypot(x, z) - 800.0F) / 900.0F, 0.0F, 1.0F);
    return std::lerp(PreviewTerrain::height_at(x, z),
                     kHigher * PreviewTerrain::height_at(x / kWider, -450.0F - std::abs(z) / kWider), away);
}

std::shared_ptr<const OverviewTile> make_tile(const OverviewTileId& id, const wire::WorldPosition& middle) {
    constexpr auto kSide = OverviewTile::kSamplesPerSide;
    const auto corner = offset_between(middle, id.corner());
    const auto step = static_cast<float>(id.step_metres());
    std::vector<std::int32_t> heights;
    heights.reserve(kSide * kSide);
    for (std::size_t i = 0; i < kSide * kSide; ++i) {
        const auto height = far_height(corner.x() + static_cast<float>(i % kSide) * step,
                                       corner.z() + static_cast<float>(i / kSide) * step);
        heights.push_back(static_cast<std::int32_t>(std::lround(height / OverviewTile::height_unit(id.level))));
    }
    return std::make_shared<const OverviewTile>(id, 1, std::move(heights));
}

std::shared_ptr<const FarLand> make_far(id<MTLDevice> device) {
    LandSurvey::Tiles tiles;
    for (const auto& id : FarSight::tiles_around(kMiddleOfRoute)) {
        tiles.emplace(id, make_tile(id, kMiddleOfRoute));
    }
    return FarLandMaker{device}.make(tiles);
}

std::shared_ptr<const DrawnLand> make_near(id<MTLDevice> device) {
    LandSnapshot land{.visit = 0, .chunks = {}};
    for (std::int64_t z = 0; z < kChunksPerSide; ++z) {
        for (std::int64_t x = 0; x < kChunksPerSide; ++x) {
            land.chunks.put(make_chunk({x, z}));
        }
    }
    auto drawn = std::make_shared<DrawnLand>();
    for (const auto& [id, chunk] : land.chunks) {
        const auto points = LandMesh::points(*chunk, land.chunks);
        const auto [lowest, highest] = std::ranges::minmax(points, {}, &LandVertex::height);
        drawn->patches.emplace(id, std::make_shared<const LandPatch>(LandPatch{.points = upload(device, points),
                                                                               .lowest = lowest.height,
                                                                               .highest = highest.height,
                                                                               .water = nil,
                                                                               .water_points = 0}));
    }
    drawn->land = std::move(land);
    return drawn;
}

}  // namespace

WorldGround RouteLand::make(id<MTLDevice> device) {
    WorldGround ground;
    ground.leave_for(0, Scene{kMiddleOfRoute});
    ground.offer(make_near(device));
    ground.update(kMiddleOfRoute);
    return ground;
}

WorldGround RouteLand::make_with_far_land(id<MTLDevice> device) {
    auto ground = make(device);
    ground.offer(make_far(device));
    return ground;
}

}  // namespace vw::client
