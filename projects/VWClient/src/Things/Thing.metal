#include <VWClient/Render/ShaderTypes.h>
#include <VWClient/Things/ThingShaderTypes.h>

#include "../Render/Clouds.h"
#include "../Render/ShadowMap.h"
#include "ThingTurn.h"

using namespace metal;

struct ThingFragment {
    float4 position [[position]];
    float3 world;
    float3 normal;
    float sunlight;
    float3 color [[flat]];
    uint material [[flat]];
    uint view [[flat]];
    uint layer [[render_target_array_index]];
    uint viewport [[viewport_array_index]];
};

/// Screens show each colour as about the square of its number.
static float3 linear(uint color) {
    const float3 shown = float3(color >> 16 & 0xFF, color >> 8 & 0xFF, color & 0xFF) / 255.0;
    return shown * shown;
}

vertex ThingFragment thing_vertex(uint id [[vertex_id]], uint instance [[instance_id]],
                                  ushort view [[amplification_id]],
                                  const device VWThingPoint* points [[buffer(VWBufferIndexVertices)]],
                                  const device VWThing* things [[buffer(VWBufferIndexThings)]],
                                  constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    const device auto& in = points[id];
    const device auto& thing = things[instance];
    const float3 size = thing.size;
    const float3 world = thing.place + turned(thing.turn, in.place * size);
    return {scene.views[view].projection_from_world * float4(world, 1.0),
            world,
            normalize(turned(thing.turn, in.normal / size)),
            sunlight_at(world, scene.sun_direction, scene.clouds),
            linear(thing.color),
            thing.material,
            view,
            0,
            0};
}

struct MaterialLook {
    /// Of one that nobody painted.
    float3 color;
    /// How much of the light it mirrors when one looks straight at it.
    float mirrors;
    float roughness;
};

/// By the numbers of things::Material, which begin at 1.
constant MaterialLook kLooks[] = {
    {{0.50, 0.48, 0.45}, 0.04, 0.90},  // stone
    {{0.42, 0.25, 0.12}, 0.04, 0.70},  // wood
    {{0.62, 0.62, 0.64}, 0.70, 0.35},  // metal
    {{0.45, 0.60, 0.58}, 0.10, 0.10},  // glass
    {{0.16, 0.16, 0.17}, 0.04, 0.80},  // rubber
    {{0.66, 0.80, 0.90}, 0.08, 0.20},  // ice
    {{0.70, 0.66, 0.60}, 0.02, 1.00},  // cloth
};
constant uint kLookCount = sizeof(kLooks) / sizeof(kLooks[0]);

/// White leaves a material as it is. Any other colour covers it, as paint does.
static float3 painted(float3 material, float3 paint) {
    constexpr float kMostThatPaintGivesBack = 0.85;
    const float is_bare = smoothstep(0.75, 1.0, min3(paint.r, paint.g, paint.b));
    return mix(paint * kMostThatPaintGivesBack, material, is_bare);
}

struct ThingShadowOut {
    float4 position [[position]];
};

vertex ThingShadowOut thing_shadow_depth_vertex(uint id [[vertex_id]], uint instance [[instance_id]],
                                                const device VWThingPoint* points [[buffer(VWBufferIndexVertices)]],
                                                const device VWThing* things [[buffer(VWBufferIndexThings)]],
                                                constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    const device auto& in = points[id];
    const device auto& thing = things[instance];
    const float3 world = thing.place + turned(thing.turn, in.place * thing.size);
    return {scene.shadow_from_world * float4(world, 1.0)};
}

[[early_fragment_tests]]
fragment float4 thing_fragment(ThingFragment in [[stage_in]],
                               depth2d<float> shadow_map [[texture(VWTextureIndexShadowMap)]],
                               constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    constant auto& look = kLooks[min(in.material - 1, kLookCount - 1)];
    const float3 sun = scene.sun_direction;
    const float3 from_eye = in.world - scene.views[in.view].eye_position;
    const float3 to_eye = -normalize(from_eye);
    const float3 normal = normalize(in.normal);
    const float sunlight = in.sunlight * shadow_visibility(shadow_map, scene, in.world, normal);

    const float3 own = painted(look.color, in.color);
    const float3 from_ground = float3(0.10, 0.11, 0.05) * (0.5 - 0.5 * normal.y);
    const float edge = pow(1.0 - saturate(dot(normal, to_eye)), 5.0);
    const float mirrors = look.mirrors + (1.0 - look.mirrors) * edge * (1.0 - look.roughness);
    const float3 mirrored = reflect(-to_eye, normal);
    const float3 sky = mix(float3(0.10, 0.13, 0.05), sky_color(float3(mirrored.x, abs(mirrored.y), mirrored.z), sun),
                           smoothstep(-look.roughness - 0.02, look.roughness + 0.02, mirrored.y));
    const float glint = pow(saturate(dot(normal, normalize(sun + to_eye))), mix(400.0, 8.0, look.roughness)) *
                        mix(2.0, 0.1, look.roughness) * sunlight;
    float3 color = own * (daylight(normal, sun, sunlight) + from_ground) * (1.0 - mirrors);
    // Metal dyes what it mirrors.
    color += (sky * mirrors + glint) * mix(float3(1.0), own, saturate(look.mirrors));
    return float4(through_air(color, from_eye, sun), 1.0);
}
