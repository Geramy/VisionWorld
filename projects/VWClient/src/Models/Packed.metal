#include <VWClient/Models/PackedShaderTypes.h>
#include <VWClient/Render/ShaderTypes.h>
#include <VWClient/Things/ThingShaderTypes.h>

#include "../Render/PackedPictures.h"
#include "../Render/ShadowMap.h"
#include "../Things/ThingTurn.h"
#include "ModelLight.h"

using namespace metal;

struct PackedFragment {
    float4 position [[position]];
    float3 world;
    float3 normal;
    float2 picture;
    float3 dye;
    float sunlight;
    ushort material [[flat]];
    uint view [[flat]];
    uint layer [[render_target_array_index]];
    uint viewport [[viewport_array_index]];
};

/// The other way round of scan::FlatDirection.
static float3 unfolded(float2 flat) {
    float3 normal = float3(flat, 1.0 - abs(flat.x) - abs(flat.y));
    const float below = saturate(-normal.z);
    normal.xy += select(float2(below), float2(-below), normal.xy >= 0.0);
    return normalize(normal);
}

vertex PackedFragment packed_vertex(uint id [[vertex_id]], uint instance [[instance_id]],
                                    ushort view [[amplification_id]],
                                    const device VWPackedPoint* points [[buffer(VWBufferIndexVertices)]],
                                    const device VWThing* things [[buffer(VWBufferIndexThings)]],
                                    const device VWPartPose* part_poses [[buffer(VWBufferIndexModel)]],
                                    constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    const device auto& in = points[id];
    const device auto& thing = things[instance];
    const ushort mat_idx = in.material & 0x00FF;
    const ushort part_id = in.material >> 8;
    const float3 share = float3(in.place[0], in.place[1], in.place[2]) / 65535.0;
    const float3 size = float3(thing.size);
    float3 local = (share - 0.5) * size;
    float3 normal = unfolded(float2(in.normal[0], in.normal[1]) / 32767.0);
    if (thing.material != 0 && part_id != 0) {
        const device auto& pose = part_poses[(thing.material - 1) + (part_id - 1)];
        const float3 pivot = pose.pivot * size;
        local = pivot + turned(pose.turn, local - pivot) + pose.offset * size;
        normal = turned(pose.turn, normal);
    }
    const float3 world = thing.place + turned(thing.turn, local);
    return {scene.views[view].projection_from_world * float4(world, 1.0),
            world,
            turned(thing.turn, normal),
            float2(in.picture[0], in.picture[1]) / 65535.0,
            unpack_unorm4x8_to_float(in.dye).rgb,
            sunlight_at(world, scene.sun_direction, scene.clouds),
            mat_idx,
            view,
            0,
            0};
}

struct PackedShadowOut {
    float4 position [[position]];
};

vertex PackedShadowOut packed_shadow_depth_vertex(uint id [[vertex_id]], uint instance [[instance_id]],
                                                  const device VWPackedPoint* points [[buffer(VWBufferIndexVertices)]],
                                                  const device VWThing* things [[buffer(VWBufferIndexThings)]],
                                                  const device VWPartPose* part_poses [[buffer(VWBufferIndexModel)]],
                                                  constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    const device auto& in = points[id];
    const device auto& thing = things[instance];
    const ushort part_id = in.material >> 8;
    const float3 share = float3(in.place[0], in.place[1], in.place[2]) / 65535.0;
    const float3 size = float3(thing.size);
    float3 local = (share - 0.5) * size;
    if (thing.material != 0 && part_id != 0) {
        const device auto& pose = part_poses[(thing.material - 1) + (part_id - 1)];
        const float3 pivot = pose.pivot * size;
        local = pivot + turned(pose.turn, local - pivot) + pose.offset * size;
    }
    const float3 world = thing.place + turned(thing.turn, local);
    return {scene.shadow_from_world * float4(world, 1.0)};
}

/// Only what has holes may leave points out, as the chip cannot skip what is behind them.
template <bool kHasHoles>
static float4 shown(PackedFragment in, bool is_front, constant VWPackedMaterial* materials, PersonTextures textures,
                    depth2d<float> shadow_map, constant VWSceneUniforms& scene) {
    constant auto& look = materials[in.material].look;
    const float2 place = materials[in.material].picture_low + in.picture * materials[in.material].picture_size;
    const float2 across = dfdx(place);
    const float2 down = dfdy(place);
    const float4 own = look.tint * float4(in.dye, 1.0) * packed(textures, look.color, place, across, down);
    if (kHasHoles && own.a < look.cut_below) {
        discard_fragment();
    }
    const float3 mixed = packed(textures, look.mixed, place, across, down).rgb;
    float3 normal = normalize(in.normal);
    if (look.slope.shelf != VWPeopleNoPicture) {
        const float2 slope = packed(textures, look.slope, place, across, down).ra * 2.0 - 1.0;
        normal = with_slopes(normal, in.world, place, float3(slope, sqrt(saturate(1.0 - dot(slope, slope)))));
    }
    const float3 face_normal = is_front ? normal : -normal;
    const float sunlight = in.sunlight * shadow_visibility(shadow_map, scene, in.world, face_normal);
    const ModelSurface surface{own.rgb, look.glow, look.roughness * mixed.r, look.metal * mixed.b, mixed.g};
    return float4(lit(surface, face_normal, in.world, sunlight,
                      scene.views[in.view].eye_position, scene.sun_direction),
                  own.a);
}

fragment float4 packed_fragment(PackedFragment in [[stage_in]], bool is_front [[front_facing]],
                                constant VWPackedMaterial* materials [[buffer(VWBufferIndexModel)]],
                                PersonTextures textures,
                                depth2d<float> shadow_map [[texture(VWTextureIndexShadowMap)]],
                                constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    return shown<false>(in, is_front, materials, textures, shadow_map, scene);
}

fragment float4 packed_cut_fragment(PackedFragment in [[stage_in]], bool is_front [[front_facing]],
                                    constant VWPackedMaterial* materials [[buffer(VWBufferIndexModel)]],
                                    PersonTextures textures,
                                    depth2d<float> shadow_map [[texture(VWTextureIndexShadowMap)]],
                                    constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    return shown<true>(in, is_front, materials, textures, shadow_map, scene);
}
