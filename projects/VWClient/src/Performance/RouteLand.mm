#include <VWClient/Performance/RouteLand.hpp>

#include <VWClient/Land/FarLandMaker.hpp>
#include <VWClient/Render/Upload.hpp>
#include <VWClientCore/Land/BareRock.hpp>
#include <VWClientCore/Land/FarSight.hpp>
#include <VWClientCore/Land/LandMesh.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Globe/PiecesAround.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

/// Where the route's own land stands under the pieces that a server would send.
wire::Vec3 on_route(const globe::PieceId& piece, std::size_t sample) {
    constexpr auto kSide = static_cast<std::uint32_t>(TerrainChunk::kSamplesPerSide);
    const auto number = static_cast<std::uint32_t>(sample);
    const auto direction = piece.direction_at(number % kSide, number / kSide);
    return RouteLand::scene().from(position_of(globe::Place::above(direction, 0.0)));
}

float near_height(float x, float z) {
    return PreviewTerrain::height_at(x, z) + RouteLand::kLiftMetres;
}

std::shared_ptr<const TerrainChunk> make_chunk(const globe::PieceId& id) {
    std::vector<std::int32_t> heights;
    heights.reserve(TerrainChunk::kSampleCount);
    for (std::size_t i = 0; i < TerrainChunk::kSampleCount; ++i) {
        const auto place = on_route(id, i);
        heights.push_back(
            static_cast<std::int32_t>(std::lround(near_height(place.x(), place.z()) * 100.0F)));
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

std::shared_ptr<const OverviewTile> make_tile(const globe::PieceId& id) {
    static_assert(OverviewTile::kSamplesPerSide == TerrainChunk::kSamplesPerSide);
    std::vector<std::int32_t> heights;
    heights.reserve(TerrainChunk::kSampleCount);
    for (std::size_t i = 0; i < TerrainChunk::kSampleCount; ++i) {
        const auto place = on_route(id, i);
        heights.push_back(static_cast<std::int32_t>(
            std::lround((far_height(place.x(), place.z()) + RouteLand::kLiftMetres) / OverviewTile::height_unit(id.level))));
    }
    return std::make_shared<const OverviewTile>(id, 1, std::move(heights));
}

std::shared_ptr<const FarLand> make_far(id<MTLDevice> device) {
    LandSurvey::Tiles tiles;
    for (const auto& id : FarSight::tiles_around(RouteLand::scene().origin())) {
        tiles.emplace(id, make_tile(id));
    }
    return FarLandMaker{device}.make(tiles);
}

std::shared_ptr<const DrawnLand> make_near(id<MTLDevice> device) {
    constexpr double kReach = PreviewTerrain::kSizeMetres / 2;
    LandSnapshot land{.visit = 0, .chunks = {}};
    for (const auto& near : globe::PiecesAround::within(kReach, place_of(RouteLand::scene().origin()),
                                                        globe::PieceId::kFinest)) {
        land.chunks.put(make_chunk(near.piece));
    }
    return RouteLand::drawn(device, std::move(land));
}

}  // namespace

std::shared_ptr<const DrawnLand> RouteLand::drawn(id<MTLDevice> device, LandSnapshot land) {
    auto drawn = std::make_shared<DrawnLand>();
    for (const auto& [id, chunk] : land.chunks) {
        const auto points = LandMesh::points(*chunk, land.chunks);
        const auto [lowest, highest] = std::ranges::minmax(points, {}, &LandVertex::height);
        drawn->patches.emplace(id, std::make_shared<const LandPatch>(LandPatch{.points = upload(device, points),
                                                                               .lowest = lowest.height,
                                                                               .highest = highest.height,
                                                                               .water = nil,
                                                                               .water_points = 0,
                                                                               .has_rock = BareRock::may_show(points, kSeaLevelMetres)}));
    }
    drawn->land = std::move(land);
    return drawn;
}

Scene RouteLand::scene() {
    // Where the pieces are as large as they get, and meet with right angles.
    return Scene{position_of(globe::Place::above({0.0, 0.0, 1.0}, 0.0))};
}

WorldGround RouteLand::make(id<MTLDevice> device) {
    WorldGround ground;
    ground.leave_for(0, scene());
    ground.offer(make_near(device));
    ground.update(scene().origin());
    return ground;
}

WorldGround RouteLand::make_with_far_land(id<MTLDevice> device) {
    auto ground = make(device);
    ground.offer(make_far(device));
    return ground;
}

}  // namespace vw::client
