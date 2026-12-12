#include <VWClient/Map/MapPass.hpp>

#include <VWClient/Map/MapSettings.hpp>
#include <VWClient/Render/ShaderTypes.h>
#include <VWClient/Render/ViewPlace.hpp>
#include <VWClientCore/Map/MapLook.hpp>
#include <VWClientCore/Movement/Heading.hpp>
#include <VWClientCore/View/HeadFollower.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>

namespace vw::client {
namespace {

/// Only the player, large enough for the button.
constexpr MapMark kOnButton{{0.0F, 0.0F}, 0.6F, MapMark::Kind::Self};

static_assert(sizeof(MapMark) == sizeof(VWMapMark) &&
              offsetof(MapMark, size) == offsetof(VWMapMark, size) &&
              offsetof(MapMark, kind) == offsetof(VWMapMark, kind));
static_assert(static_cast<int>(MapMark::Kind::Person) == VWMapMarkPerson &&
              static_cast<int>(MapMark::Kind::North) == VWMapMarkNorth &&
              static_cast<int>(MapMark::Kind::Self) == VWMapMarkSelf);

HeadPose pose_of(const simd_float4x4& from_head) {
    const auto place = from_head.columns[3];
    const auto up = from_head.columns[1];
    const auto forward = -from_head.columns[2];
    return {place.x, place.y, place.z,
            Heading::of({forward.x, forward.y, forward.z}, {up.x, up.y, up.z}),
            std::asin(std::clamp(forward.y, -1.0F, 1.0F))};
}

ViewPlace place_in(const simd_float4x4& from_head) {
    return ViewPlace::at(from_head, MapLook::kYaw, MapLook::kPitch, MapLook::kMetres);
}

wire::Vec3 plain(simd_float3 v) {
    return {v.x, v.y, v.z};
}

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
                      const TerrainPass& land) {
    if (!MapSettings::is_shown()) {
        target_.reset();
        return;
    }
    const auto seconds = seconds_until(moment.shown_at);
    const auto radius = fold(seconds);
    const auto world_from_head = simd_mul(moment.world_from_room, moment.room_from_head);
    const auto place = place_in(world_from_head);
    disc_.centre = place.centre;
    disc_.right = place.right * radius;
    disc_.up = place.up * radius;
    const auto in_room = place_in(moment.room_from_head);
    target_ = RoundTarget{plain(in_room.centre), plain(in_room.right * radius),
                          plain(in_room.up * radius)};

    const auto head = pose_of(world_from_head);
    const MapLens lens{{head.x, head.z}, head.yaw,
                       MapLook::kReachMetres * radius / MapLook::kRadiusMetres};
    if (sheet_.update({head.x, head.z}, MapLook::kReachMetres, false, seconds)) {
        land_.draw(commands, moment, land, sheet_.middle());
    }
    lay_sheet(lens);
    placed_ = folded_ > 0.5F ? std::span{&kOnButton, 1} : marks_.place(lens, moment.others);
}

float MapPass::fold(float seconds) {
    const auto change = seconds / MapLook::kFoldSeconds;
    folded_ = std::clamp(folded_ + (MapSettings::is_folded() ? change : -change), 0.0F, 1.0F);
    return std::lerp(MapLook::kRadiusMetres, MapLook::kButtonMetres,
                     folded_ * folded_ * (3.0F - 2.0F * folded_));
}

float MapPass::seconds_until(double shown_at) {
    const auto seconds = shown_at - std::exchange(shown_at_, shown_at);
    constexpr double kLongestFrame = 0.1;
    return static_cast<float>(std::clamp(seconds, 0.0, kLongestFrame));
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
