#include <VWClient/Render/SeaShape.h>
#include <VWClient/Render/ShaderTypes.h>

#include "Clouds.h"
#include "LandPiece.h"

using namespace metal;

struct WaterFragment {
    float4 position [[position]];
    float3 world;
    uint view [[flat]];
    uint layer [[render_target_array_index]];
    uint viewport [[viewport_array_index]];
};

/// Rings around where the scene begins, close together near the eye. The sea falls away with
/// the planet as they get wider: by a hand's breadth 500 m away and by 42 m at the rim.
vertex WaterFragment water_vertex(uint id [[vertex_id]], ushort view [[amplification_id]],
                                  constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    constexpr uint2 corners[] = {{0, 0}, {1, 0}, {0, 1}, {0, 1}, {1, 0}, {1, 1}};
    const uint cell = id / 6;
    const uint2 corner = corners[id % 6] + uint2(cell / VWSeaSpokes, cell % VWSeaSpokes);
    const float share = float(corner.x) / float(VWSeaRings);
    const float away = float(VWSeaReachMetres) * share * share;
    const float turn = 2.0 * M_PI_F * float(corner.y % VWSeaSpokes) / float(VWSeaSpokes);
    const float below = away * away / (2.0 * float(VWPlanetRadiusMetres));
    const float3 world = float3(away * sin(turn), scene.sea_level - below, away * cos(turn));
    return {scene.views[view].projection_from_world * float4(world, 1.0), world, view, 0, 0};
}

/// See WaterMesh.
vertex WaterFragment river_vertex(uint id [[vertex_id]], ushort view [[amplification_id]],
                                  const device packed_float3* points [[buffer(VWBufferIndexVertices)]],
                                  constant VWLandPiece& piece [[buffer(VWBufferIndexLand)]],
                                  constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    const float3 point = points[id];
    const float2 place = point.xz / (float(VWLandPointsPerSide - 1) * piece.metres_apart);
    const float3 world = piece_point(piece, place, point.y, 0.0).world;
    return {scene.views[view].projection_from_world * float4(world, 1.0), world, view, 0, 0};
}

/// Small waves in several directions. They fade with distance, where they would
/// only shimmer. `point` counts from where the pattern of the ground begins, and the waves
/// repeat with it, so that they stay where they are when the scene begins somewhere else.
static float3 wave_normal(float2 point, float time, float distance) {
    /// How many waves there are along each side of the pattern.
    constexpr float2 counts[] = {{65, 49}, {-77, 133}, {282, -82}, {-112, -548}};
    constexpr float kTurn = 2.0 * M_PI_F / float(VWGroundPeriodMetres);
    float2 slope = 0.0;
    for (int i = 0; i < 4; ++i) {
        const float2 waves = counts[i] * kTurn;
        const float frequency = length(waves);
        const float phase = dot(point, waves) + time * sqrt(9.8 * frequency);
        slope += waves / frequency * cos(phase) * 0.045;
    }
    slope *= exp(-distance * 0.012);
    return normalize(float3(-slope.x, 1.0, -slope.y));
}

fragment float4 water_fragment(WaterFragment in [[stage_in]], CloudPictures pictures,
                               constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    const float3 from_eye = in.world - scene.views[in.view].eye_position;
    const float distance = length(from_eye);
    const float3 direction = from_eye / distance;
    const float3 normal = wave_normal(in.world.xz + scene.ground_offset, scene.time_seconds, distance);

    float3 bounced = reflect(direction, normal);
    bounced.y = abs(bounced.y);
    const float fresnel = 0.02 + 0.98 * pow(1.0 - saturate(dot(-direction, normal)), 5.0);
    const float3 color = mix(float3(0.01, 0.10, 0.13), cloudy_sky(in.world, bounced, scene.sun_direction, scene.clouds, pictures), fresnel);
    return float4(through_air(color, from_eye, scene.sun_direction), mix(0.78, 1.0, fresnel));
}
