#include <VWClient/Map/MapPass.hpp>

#include <VWClient/Render/ShaderTypes.h>
#include <VWClientCore/Map/MapLook.hpp>
#include <VWClientCore/Movement/Heading.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>

namespace vw::client {
namespace {

NSString* const kSetting = @"ShowMap";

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

simd_float2 vector(const MapLens::Place& place) {
    return {place.x, place.z};
}

}  // namespace

MapPass::MapPass(const PipelineFactory& factory, id<MTLDevice> device)
    : disc_pipeline_(factory.make_pipeline(@"map_disc_vertex", @"map_disc_fragment",
                                           Blending::Transparent)),
      mark_pipeline_(factory.make_pipeline(@"map_mark_vertex", @"map_mark_fragment",
                                           Blending::Transparent)),
      depth_(factory.make_depth_state(DepthUse::TestAndWrite)),
      land_(device),
      follower_(MapLook::kPlace) {
    [NSUserDefaults.standardUserDefaults registerDefaults:@{kSetting : @YES}];
}

void MapPass::prepare(id<MTLCommandBuffer> commands, const MapMoment& moment,
                      const TerrainPass& land) {
    is_shown_ = [NSUserDefaults.standardUserDefaults boolForKey:kSetting];
    if (!is_shown_) {
        return;
    }
    const auto seconds = seconds_until(moment.shown_at);
    hang(follower_.follow(pose_of(moment.room_from_head), seconds), moment.world_from_room);

    const auto head = pose_of(simd_mul(moment.world_from_room, moment.room_from_head));
    const MapLens lens{{head.x, head.z}, head.yaw, MapLook::kReachMetres};
    if (sheet_.update({head.x, head.z}, lens.reach(), false, seconds)) {
        land_.draw(commands, moment, land, sheet_.middle());
    }
    lay_sheet(lens);
    placed_ = marks_.place(lens, moment.others);
}

float MapPass::seconds_until(double shown_at) {
    const auto seconds = shown_at - std::exchange(shown_at_, shown_at);
    constexpr double kLongestFrame = 0.1;
    return static_cast<float>(std::clamp(seconds, 0.0, kLongestFrame));
}

void MapPass::hang(const FollowedPlace& place, const simd_float4x4& world_from_room) {
    const auto turn = simd_mul(simd_quaternion(place.yaw, simd_float3{0, 1, 0}),
                               simd_quaternion(place.pitch, simd_float3{1, 0, 0}));
    const auto in_world = [&](simd_float3 direction) {
        return simd_mul(world_from_room, simd_make_float4(simd_act(turn, direction), 0)).xyz;
    };
    disc_.centre = simd_mul(world_from_room, simd_float4{place.x, place.y, place.z, 1}).xyz;
    disc_.right = in_world(simd_float3{MapLook::kRadiusMetres, 0, 0});
    disc_.up = in_world(simd_float3{0, MapLook::kRadiusMetres, 0});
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
    if (!is_shown_) {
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
