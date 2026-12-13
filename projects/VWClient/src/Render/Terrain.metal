#include <VWClient/Render/ShaderTypes.h>

#include "Clouds.h"
#include "KeptGround.h"
#include "LandPiece.h"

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
static half4 lit_ground(GroundSurface ground, TerrainFragment in, constant VWSceneUniforms& scene) {
    const half3 light = daylight(ground.normal, half3(scene.sun_direction), in.sunlight);
    return half4(ground.color * light * in.air.w + in.air.xyz, 1.0h);
}

fragment half4 terrain_fragment(TerrainFragment in [[stage_in]], GroundTextures textures,
                                constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    const float away = distance(in.world, scene.views[in.view].eye_position);
    const auto ground = ground_surface(textures, scene, in.world, dfdx(in.world) * scene.ground_blur,
                                       dfdy(in.world) * scene.ground_blur, normalize(in.normal), away);
    return lit_ground(ground, in, scene);
}

/// The same for the server's land, which reads most of it from pictures.
template <typename Kinds>
fragment half4 kept_land_fragment(TerrainFragment in [[stage_in]], GroundTextures textures, KeptPictures pictures,
                                  constant VWKeptGround& kept [[buffer(VWBufferIndexLand)]],
                                  constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    const float away = distance(in.world, scene.views[in.view].eye_position);
    const GroundPlace place{in.world, float3(scene.ground_offset.x, 0.0, scene.ground_offset.y),
                            dfdx(in.world) * scene.ground_blur, dfdy(in.world) * scene.ground_blur};
    const auto ground = kept_ground<Kinds>(textures, pictures, kept, {in.cells, dfdx(in.cells) * scene.ground_blur, dfdy(in.cells) * scene.ground_blur}, place,
                                           in.world.y - scene.sea_level, normalize(in.normal), away);
    return lit_ground(ground, in, scene);
}

template [[host_name("kept_land_fragment")]] fragment half4 kept_land_fragment<AllGround>(
    TerrainFragment, GroundTextures, KeptPictures, constant VWKeptGround&, constant VWSceneUniforms&);
/// Trial.
fragment half4 kept_soft_land_fragment(TerrainFragment in [[stage_in]], metal::sampler tiled [[sampler(VWSamplerIndexGround)]],
                                       metal::texture2d_array<half> colors [[texture(VWTextureIndexFinishedColors)]],
                                       metal::texture2d_array<half> leans [[texture(VWTextureIndexFinishedLeans)]],
                                       constant VWKeptGround& kept [[buffer(VWBufferIndexLand)]],
                                       constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    const float away = distance(in.world, scene.views[in.view].eye_position);
    const float size = clamp(log2(away), 0.0, float(VWFinishedLayers - 1));
    const uint layer = min(uint(size), uint(VWFinishedLayers - 2));
    const half part = half(size - float(layer));
    const float one = 1.0 / (kept.finished_cells * kept.finished_points);
    const float blur = scene.ground_blur * kGroundSoftness;
    const float2 from = (in.cells - kept.finished_middle) * one;
    const float2 across = dfdx(in.cells) * (one * blur), down = dfdy(in.cells) * (one * blur);
    half4 color = 0.0h, lean = 0.0h;
    for (uint i = 0; i < 2; ++i) {
        const float scale = 1.0 / float(1u << (layer + i));
        const gradient2d change(across * scale, down * scale);
        const half share = i == 0 ? 1.0h - part : part;
        color += share * colors.sample(tiled, from * scale + 0.5, layer + i, change);
        lean += share * leans.sample(tiled, from * scale + 0.5, layer + i, change);
    }
    const GroundSurface ground{color.rgb * 2.0h, normalize(half3(normalize(in.normal)) + (lean.rgb - 0.5h) * 4.0h)};
    return lit_ground(ground, in, scene);
}
