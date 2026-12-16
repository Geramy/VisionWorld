#include <VWClient/Render/ShaderTypes.h>

#include "Clouds.h"
#include "KeptGround.h"
#include "LandPiece.h"
#include "ShadowMap.h"

using namespace metal;

struct TerrainFragment {
    float4 position [[position]];
    float3 world;
    float3 normal;
    /// Where it lies in the kept pictures of the ground; see VWLandPiece.
    float2 cells;
    /// Clouds are so wide that each corner of a triangle can have its own value.
    half sunlight;
    /// See air_between().
    half4 air;
    uint view [[flat]];
    uint layer [[render_target_array_index]];
    uint viewport [[viewport_array_index]];
};

vertex TerrainFragment terrain_vertex(uint id [[vertex_id]], ushort view [[amplification_id]],
                                      const device VWTerrainVertex* vertices [[buffer(VWBufferIndexVertices)]],
                                      constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    const device auto& in = vertices[id];
    return {scene.views[view].projection_from_world * float4(in.position, 1.0),
            in.position, in.normal, 0.0, half(sunlight_at(in.position, scene.sun_direction, scene.clouds)),
            half4(air_between(in.position - scene.views[view].eye_position, scene.sun_direction)), view, 0, 0};
}

/// In cells from the corner of the chunk, as in LandMesh::place_of().
static float2 land_place(uint point) {
    constexpr uint kSide = VWLandPointsPerSide;
    if (point < kSide * kSide) {
        return float2(point % kSide, point / kSide);
    }
    const uint along = (point - kSide * kSide) % kSide;
    const uint edge = (point - kSide * kSide) / kSide;
    const uint across = edge % 2 == 0 ? 0 : kSide - 1;
    return edge < 2 ? float2(along, across) : float2(across, along);
}

vertex TerrainFragment land_vertex(uint id [[vertex_id]], ushort view [[amplification_id]],
                                   const device VWLandVertex* points [[buffer(VWBufferIndexVertices)]],
                                   constant VWLandPiece& piece [[buffer(VWBufferIndexLand)]],
                                   constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    const device auto& in = points[id];
    const float2 cells = land_place(id);
    const PiecePoint point = piece_point(piece, cells / float(VWLandPointsPerSide - 1), in.height,
                                         float2(in.rise_x, in.rise_z));
    return {scene.views[view].projection_from_world * float4(point.world, 1.0), point.world, point.normal,
            piece.kept_corner + cells,
            half(sunlight_at(point.world, scene.sun_direction, scene.clouds)),
            half4(air_between(point.world - scene.views[view].eye_position, scene.sun_direction)), view, 0, 0};
}

/// What reaches the eye from the ground.
static half4 lit_ground(GroundSurface ground, TerrainFragment in, depth2d<float> shadow_map,
                        constant VWSceneUniforms& scene) {
    const half vis = half(shadow_visibility(shadow_map, scene, in.world, float3(ground.normal)));
    const half3 light = daylight(ground.normal, half3(scene.sun_direction), in.sunlight * vis);
    return half4(ground.color * light * in.air.w + in.air.xyz, 1.0h);
}

fragment half4 terrain_fragment(TerrainFragment in [[stage_in]], GroundTextures textures,
                                depth2d<float> shadow_map [[texture(VWTextureIndexShadowMap)]],
                                constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    const float away = distance(in.world, scene.views[in.view].eye_position);
    const auto ground = ground_surface(textures, scene, in.world, dfdx(in.world) * scene.ground_blur,
                                       dfdy(in.world) * scene.ground_blur, normalize(in.normal), away);
    return lit_ground(ground, in, shadow_map, scene);
}

/// The same for the server's land, which reads most of it from pictures.
template <typename Kinds>
fragment half4 kept_land_fragment(TerrainFragment in [[stage_in]], GroundTextures textures, KeptPictures pictures,
                                  depth2d<float> shadow_map [[texture(VWTextureIndexShadowMap)]],
                                  constant VWKeptGround& kept [[buffer(VWBufferIndexLand)]],
                                  constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    const float away = distance(in.world, scene.views[in.view].eye_position);
    const GroundPlace place{in.world, float3(scene.ground_offset.x, 0.0, scene.ground_offset.y),
                            dfdx(in.world) * scene.ground_blur, dfdy(in.world) * scene.ground_blur};
    const auto ground = kept_ground<Kinds>(textures, pictures, kept, {in.cells, dfdx(in.cells) * scene.ground_blur, dfdy(in.cells) * scene.ground_blur}, place,
                                           in.world.y - scene.sea_level, normalize(in.normal), away);
    return lit_ground(ground, in, shadow_map, scene);
}

template [[host_name("kept_land_fragment")]] fragment half4 kept_land_fragment<AllGround>(
    TerrainFragment, GroundTextures, KeptPictures, depth2d<float>, constant VWKeptGround&, constant VWSceneUniforms&);
template [[host_name("kept_soft_land_fragment")]] fragment half4 kept_land_fragment<SoftGround>(
    TerrainFragment, GroundTextures, KeptPictures, depth2d<float>, constant VWKeptGround&, constant VWSceneUniforms&);
