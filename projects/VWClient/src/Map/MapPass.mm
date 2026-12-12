#include <VWClient/Map/MapPass.hpp>

#include <VWClient/Map/MapSettings.hpp>
#include <VWClient/Render/ShaderTypes.h>
#include <VWClientCore/Map/MapLook.hpp>
#include <VWClientCore/Movement/Heading.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>

namespace vw::client {
namespace {

constexpr auto kName = "map";

/// Only the player, large enough for the button.
constexpr MapMark kOnButton{{0.0F, 0.0F}, 0.6F, MapMark::Kind::Self};

static_assert(sizeof(MapMark) == sizeof(VWMapMark) &&
              offsetof(MapMark, size) == offsetof(VWMapMark, size) &&
              offsetof(MapMark, kind) == offsetof(VWMapMark, kind));
static_assert(static_cast<int>(MapMark::Kind::Person) == VWMapMarkPerson &&
              static_cast<int>(MapMark::Kind::North) == VWMapMarkNorth &&
              static_cast<int>(MapMark::Kind::Self) == VWMapMarkSelf);

simd_float2 vector(const MapLens::Place& place) {
    return {place.x, place.z};
}

}  // namespace

MapPass::MapPass(const PipelineFactory& factory, id<MTLDevice> device)
    : disc_pipeline_(factory.make_pipeline(@"map_disc_vertex", @"map_disc_fragment",
                                           Blending::Transparent)),
      mark_pipeline_(factory.make_pipeline(@"map_mark_vertex", @"map_mark_fragment",
                                           Blending::Transparent)),
      depth_(factory.make_depth_state(DepthUse::CoverAll)),
      land_(device),
      folded_(MapSettings::is_folded() ? 1.0F : 0.0F) {}

void MapPass::prepare(id<MTLCommandBuffer> commands, const MapMoment& moment,
                      const TerrainPass& built_in, PlayerHud& hud) {
    fold(hud.seconds());
    hang(hud);
    const bool was_shown = target_.has_value();
    target_ = hud.target_of(kName, radius());
    const auto place = hud.place_of(kName);
    if (!place) {
        return;
    }
    disc_.centre = place->centre;
    disc_.right = place->right * radius();
    disc_.up = place->up * radius();

    const auto from_head = simd_mul(moment.world_from_room, moment.room_from_head);
    const auto up = from_head.columns[1];
    const auto forward = -from_head.columns[2];
    const MapLens::Place head{from_head.columns[3].x, from_head.columns[3].z};
    const MapLens lens{head, Heading::of({forward.x, forward.y, forward.z}, {up.x, up.y, up.z}),
                       MapLook::kReachMetres * radius() / MapLook::kRadiusMetres};
    // Land that came while the map was hidden may have gone unseen.
    const auto* land = moment.world.ground.server_land();
    const bool is_new = std::exchange(seen_land_, land) != land || !was_shown;
    if (sheet_.update(head, MapLook::kReachMetres, is_new, hud.seconds())) {
        land_.draw(commands, moment, built_in, sheet_.middle());
    }
    lay_sheet(lens);
    placed_ = folded_ > 0.5F ? std::span{&kOnButton, 1} : marks_.place(lens, moment.world.others);
}

void MapPass::fold(float seconds) {
    const auto change = seconds / MapLook::kFoldSeconds;
    folded_ = std::clamp(folded_ + (MapSettings::is_folded() ? change : -change), 0.0F, 1.0F);
}

float MapPass::radius() const {
    return std::lerp(MapLook::kRadiusMetres, MapLook::kButtonMetres,
                     folded_ * folded_ * (3.0F - 2.0F * folded_));
}

void MapPass::hang(PlayerHud& hud) {
    const auto point = MapSettings::is_shown() ? std::optional{MapSettings::point()} : std::nullopt;
    const auto is_same = std::exchange(point_, point) == point;
    if (std::exchange(hung_radius_, radius()) == radius() && is_same) {
        return;
    }
    if (point) {
        const auto half = radius() + (1.0F - folded_) * MapLook::kMarkMetres;
        hud.put({.name = kName,
                 .point = *point,
                 .half_width_metres = half,
                 .half_height_metres = half,
                 .importance = 1});
    } else {
        hud.take_off(kName);
    }
}

void MapPass::lay_sheet(const MapLens& lens) {
    const auto at = [&](const MapPoint& point) {
        return vector(sheet_.on_sheet(lens.to_world(point)));
    };
    disc_.sheet_centre = at({0, 0});
    disc_.sheet_right = at({1, 0}) - disc_.sheet_centre;
    disc_.sheet_up = at({0, 1}) - disc_.sheet_centre;
}

void MapPass::encode(id<MTLRenderCommandEncoder> encoder) const {
    if (!target_) {
        return;
    }
    [encoder setDepthStencilState:depth_];
    [encoder setVertexBytes:&disc_ length:sizeof(disc_) atIndex:VWMapBufferIndexDisc];

    [encoder setRenderPipelineState:disc_pipeline_];
    [encoder setFragmentTexture:land_.picture() atIndex:0];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];

    [encoder setRenderPipelineState:mark_pipeline_];
    [encoder setVertexBytes:placed_.data() length:placed_.size_bytes() atIndex:VWMapBufferIndexMarks];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangleStrip
                vertexStart:0
                vertexCount:4
              instanceCount:placed_.size()];
}

}  // namespace vw::client
