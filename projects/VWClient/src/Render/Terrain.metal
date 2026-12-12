#include <VWClient/Render/ShaderTypes.h>

#include "Atmosphere.h"

using namespace metal;

struct TerrainFragment {
    float4 position [[position]];
    float3 world;
    float3 normal;
    uint view [[flat]];
    uint layer [[render_target_array_index]];
    uint viewport [[viewport_array_index]];
};

vertex TerrainFragment terrain_vertex(uint id [[vertex_id]], ushort view [[amplification_id]],
                                      const device VWTerrainVertex* vertices [[buffer(VWBufferIndexVertices)]],
                                      constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    const device auto& in = vertices[id];
    return {scene.views[view].projection_from_world * float4(in.position, 1.0),
            in.position, in.normal, view, 0, 0};
}

static float hash(float2 cell) {
    return fract(sin(dot(cell, float2(127.1, 311.7))) * 43758.5453);
}

static float noise(float2 point) {
    const float2 cell = floor(point);
    const float2 t = smoothstep(0.0, 1.0, fract(point));
    return mix(mix(hash(cell), hash(cell + float2(1, 0)), t.x),
               mix(hash(cell + float2(0, 1)), hash(cell + float2(1, 1)), t.x), t.y);
}

/// Picks the ground from its height, then lets steep slopes show bare rock.
/// Noise shifts the heights so the bands do not look like contour lines.
static float3 ground_color(float3 world, float3 normal, float sea_level) {
    const float broad = noise(world.xz * 0.06);
    const float fine = noise(world.xz * 1.7) * 0.6 + noise(world.xz * 7.0) * 0.4;
    const float height = world.y - sea_level + (broad - 0.5) * 5.0;

    const float3 sand = float3(0.60, 0.50, 0.33);
    const float3 grass = mix(float3(0.10, 0.20, 0.05), float3(0.21, 0.28, 0.09), broad);
    const float3 rock = float3(0.25, 0.23, 0.21);
    const float3 snow = float3(0.86, 0.90, 0.96);

    float3 color = mix(sand, grass, smoothstep(2.0, 4.0, height));
    color = mix(color, rock, smoothstep(45.0, 70.0, height));
    color = mix(color, rock, smoothstep(0.80, 0.62, normal.y));
    color = mix(color, snow, smoothstep(85.0, 105.0, height) * smoothstep(0.45, 0.65, normal.y));
    return color * (0.75 + 0.5 * fine);
}

fragment float4 terrain_fragment(TerrainFragment in [[stage_in]],
                                 constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    const float3 normal = normalize(in.normal);
    const float3 sun = float3(1.0, 0.93, 0.80) * 1.15 * saturate(dot(normal, scene.sun_direction));
    const float3 sky = float3(0.30, 0.38, 0.50) * (0.5 + 0.5 * normal.y);
    const float3 color = ground_color(in.world, normal, scene.sea_level) * (sun + sky);
    return float4(through_air(color, in.world - scene.views[in.view].eye_position, scene.sun_direction), 1.0);
}
