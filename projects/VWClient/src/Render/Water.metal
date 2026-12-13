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

/// Mirrors the sky without its clouds.
struct PlainWater {
    static constant bool mirrors_clouds = false, has_ripples = false;
};
struct UsualWater {
    static constant bool mirrors_clouds = true, has_ripples = false;
};
/// Has ripples between the small waves, down to a quarter of a metre.
struct FineWater {
    static constant bool mirrors_clouds = true, has_ripples = true;
};

constant float kWaveTurn = 2.0 * M_PI_F / float(VWGroundPeriodMetres);

/// How a wave leans that has so many tops along each side of the pattern.
static float2 wave_slope(float2 count, float2 point, float time, float steepness) {
    const float2 waves = count * kWaveTurn;
    const float frequency = length(waves);
    return waves / frequency * cos(dot(point, waves) + time * sqrt(9.8 * frequency)) * steepness;
}

static float2 ripple_slope(float2 point, float time, float distance) {
    constexpr float2 counts[] = {{911, 677}, {-1523, 1201}, {2213, -2657}, {-4001, -1187}};
    float2 slope = 0.0;
    for (int i = 0; i < 4; ++i) {
        // Each fades before its tops lie as close together as pixels do.
        slope += wave_slope(counts[i], point, time, 0.05 * exp(-distance * length(counts[i]) * 5e-5));
    }
    return slope;
}

/// Small waves in several directions. They fade with distance, where they would
/// only shimmer. `point` counts from where the pattern of the ground begins, and the waves
/// repeat with it, so that they stay where they are when the scene begins somewhere else.
static float2 waves_slope(float2 point, float time, float distance) {
    constexpr float2 counts[] = {{65, 49}, {-77, 133}, {282, -82}, {-112, -548}};
    float2 slope = 0.0;
    for (int i = 0; i < 4; ++i) {
        slope += wave_slope(counts[i], point, time, 0.045);
    }
    return slope * exp(-distance * 0.012);
}

template <typename Detail>
fragment float4 water_fragment(WaterFragment in [[stage_in]], CloudPictures pictures,
                               constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    const float3 from_eye = in.world - scene.views[in.view].eye_position;
    const float distance = length(from_eye);
    const float3 direction = from_eye / distance;
    const float2 point = in.world.xz + scene.ground_offset;
    float2 slope = waves_slope(point, scene.time_seconds, distance);
    if (Detail::has_ripples) {
        slope += ripple_slope(point, scene.time_seconds, distance);
    }
    const float3 normal = normalize(float3(-slope.x, 1.0, -slope.y));

    float3 bounced = reflect(direction, normal);
    bounced.y = abs(bounced.y);
    const float fresnel = 0.02 + 0.98 * pow(1.0 - saturate(dot(-direction, normal)), 5.0);
    const float3 sky = Detail::mirrors_clouds
                           ? cloudy_sky<UsualClouds>(in.world, bounced, scene.sun_direction, scene.clouds, pictures)
                           : sky_color(bounced, scene.sun_direction);
    const float3 color = mix(float3(0.01, 0.10, 0.13), sky, fresnel);
    return float4(through_air(color, from_eye, scene.sun_direction), mix(0.78, 1.0, fresnel));
}

template [[host_name("water_plain_fragment")]] fragment float4 water_fragment<PlainWater>(
    WaterFragment, CloudPictures, constant VWSceneUniforms&);
template [[host_name("water_fragment")]] fragment float4 water_fragment<UsualWater>(
    WaterFragment, CloudPictures, constant VWSceneUniforms&);
template [[host_name("water_fine_fragment")]] fragment float4 water_fragment<FineWater>(
    WaterFragment, CloudPictures, constant VWSceneUniforms&);
