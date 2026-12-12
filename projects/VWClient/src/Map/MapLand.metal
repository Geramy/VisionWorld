#include <VWClient/Map/MapShaderTypes.h>
#include <VWClient/Render/ShaderTypes.h>

#include <metal_stdlib>

#include "../Render/GroundMix.h"

using namespace metal;

// The land from above. North is at the top and the light comes from the north-west,
// as on any map.

struct MapLandFragment {
    float4 position [[position]];
    float2 place;
    float height_above_sea;
    float2 rise;
};

static MapLandFragment map_land(float3 world, float2 rise, constant VWMapSheet& sheet) {
    const float2 from_middle = (world.xz - sheet.middle) / (0.5 * sheet.metres);
    return {float4(from_middle.x, -from_middle.y, 0.5, 1.0), world.xz + sheet.ground_offset,
            world.y - sheet.sea_level, rise};
}

vertex MapLandFragment map_land_vertex(uint id [[vertex_id]],
                                       const device VWLandVertex* points [[buffer(VWBufferIndexVertices)]],
                                       constant float3& corner [[buffer(VWMapBufferIndexCorner)]],
                                       constant VWMapSheet& sheet [[buffer(VWMapBufferIndexSheet)]]) {
    const device auto& in = points[id];
    const float2 place = float2(id % VWLandPointsPerSide, id / VWLandPointsPerSide);
    return map_land(corner + float3(place.x, in.height, place.y), float2(in.rise_x, in.rise_z), sheet);
}

vertex MapLandFragment map_built_in_vertex(uint id [[vertex_id]],
                                           const device VWTerrainVertex* vertices [[buffer(VWBufferIndexVertices)]],
                                           constant VWMapSheet& sheet [[buffer(VWMapBufferIndexSheet)]]) {
    const device auto& in = vertices[id];
    return map_land(in.position, -in.normal.xz / in.normal.y, sheet);
}

static float3 map_color(VWGround ground) {
    switch (ground) {
        case VWGroundSand:
            return float3(0.72, 0.58, 0.35);
        case VWGroundRock:
            return float3(0.34, 0.31, 0.29);
        case VWGroundSnow:
            return float3(0.90, 0.93, 0.97);
        // Bare spots in the grass are too small for a map.
        default:
            return float3(0.22, 0.35, 0.10);
    }
}

/// The kinds of ground are the ones underfoot, but in clear and even colours, because a
/// map must be read at a glance.
static float3 dry_color(float2 place, float height, float upright) {
    const GroundMix ground = ground_mix(place, height, upright);
    float3 color = 0.0;
    for (int i = 0; i < GroundMix::kKinds; ++i) {
        color += ground.shares[i] * map_color(ground.kinds[i]);
    }
    return color;
}

fragment float4 map_land_fragment(MapLandFragment in [[stage_in]],
                                  constant VWMapSheet& sheet [[buffer(VWMapBufferIndexSheet)]]) {
    constexpr float kSteeper = 3.0;
    const float3 normal = normalize(float3(-in.rise.x * kSteeper, 1.0, -in.rise.y * kSteeper));
    const float3 light = normalize(float3(-1.0, 1.3, -1.0));
    const float relief = saturate(dot(normal, light)) / light.y;

    const float upright = rsqrt(1.0 + length_squared(in.rise));
    const float3 land = dry_color(in.place, in.height_above_sea, upright) * mix(0.3, 1.0, relief);
    const float deep = smoothstep(0.0, 14.0, -in.height_above_sea);
    const float3 water = mix(float3(0.10, 0.36, 0.42), float3(0.015, 0.10, 0.21), deep);
    return float4(mix(water, land, smoothstep(-0.2, 0.2, in.height_above_sea)), 1.0);
}
