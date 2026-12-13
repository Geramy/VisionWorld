#include <VWClient/Render/ShaderTypes.h>

#include "Clouds.h"
#include "GroundMix.h"
#include "GroundTexture.h"
#include "LandPiece.h"

using namespace metal;

struct FarLandFragment {
    float4 position [[position]];
    half3 normal;
    half3 color;
    /// How much bare rock there is.
    half rock;
    /// In metres from where the pattern of the ground begins.
    float2 place;
    half sunlight;
    /// See air_between().
    half4 air;
    uint layer [[render_target_array_index]];
    uint viewport [[viewport_array_index]];
};

/// The points are too far apart for any noise of the ground.
struct EvenGroundNoise {
    float noise(VWGroundNoise, float2, float) const { return 0.5; }
};

vertex FarLandFragment far_land_vertex(uint id [[vertex_id]], ushort view [[amplification_id]],
                                       const device VWLandVertex* points [[buffer(VWBufferIndexVertices)]],
                                       constant VWLandPiece& piece [[buffer(VWBufferIndexLand)]],
                                       constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    // Deeper than the land beside it can be, whatever its cells.
    constexpr float kSkirtCells = 4.0;
    const uint point = id & ~uint(VWFarSkirtHangs);
    const device auto& in = points[point];
    const float2 place = float2(point % VWLandPointsPerSide, point / VWLandPointsPerSide) /
                         float(VWLandPointsPerSide - 1);
    const float hang = (id & VWFarSkirtHangs) != 0 ? kSkirtCells * piece.metres_apart : 0.0;
    const PiecePoint land = piece_point(piece, place, in.height, float2(in.rise_x, in.rise_z));
    const GroundMix mixed = ground_mix(EvenGroundNoise{}, 0.0, in.height - piece.sea_height, land.normal.y);
    float3 color = 0.0;
    for (int i = 0; i < GroundMix::kKinds; ++i) {
        color += mixed.shares[i] * mixed.colors[i];
    }
    return {scene.views[view].projection_from_world * float4(land.world - piece.up * hang, 1.0), half3(land.normal),
            half3(color), half(mixed.shares[3]), land.world.xz + scene.ground_offset,
            half(sunlight_at(land.world, scene.sun_direction, scene.clouds)),
            half4(air_between(land.world - scene.views[view].eye_position, scene.sun_direction)), 0, 0};
}

/// One look at the widest tiles of a ground, which show further away than any near land.
static GroundDetail far_detail(GroundTextures textures, VWGround ground, float2 place, half strength) {
    constexpr float kTilesPerMetre = 1.0 / 512.0;
    const float2 spot = place * kTilesPerMetre;
    const GroundDetail detail = ground_detail(ground, textures.detail.sample(textures.tiled, spot, ground));
    return {mix(half3(1.0h), detail.color, strength), detail.slope * strength};
}

fragment half4 far_land_fragment(FarLandFragment in [[stage_in]], GroundTextures textures,
                                 constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    const GroundDetail rock = far_detail(textures, VWGroundRock, in.place, 0.5h * in.rock);
    const GroundDetail soft = far_detail(textures, VWGroundWide, in.place, 0.6h * (1.0h - in.rock));
    const half2 slope = rock.slope + soft.slope;
    const half3 normal = normalize(normalize(in.normal) + half3(slope.x, 0.0h, slope.y));
    const half3 light = daylight(normal, half3(scene.sun_direction), in.sunlight);
    return half4(in.color * rock.color * soft.color * light * in.air.w + in.air.xyz, 1.0h);
}
