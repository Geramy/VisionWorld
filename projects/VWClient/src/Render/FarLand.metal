#include <VWClient/Render/ShaderTypes.h>

#include "Clouds.h"
#include "GroundMix.h"
#include "GroundTexture.h"
#include "LandPiece.h"

using namespace metal;

struct FarLandFragment {
    float4 position [[position]];
    /// From 0 to 1 along the sides of the tile.
    float2 place;
    /// In metres from where the pattern of the ground begins.
    float2 pattern;
    /// Where the light of the sun comes through the low clouds, in their pattern.
    float2 clouds;
    /// See air_between().
    half4 air;
    uint layer [[render_target_array_index]];
    uint viewport [[viewport_array_index]];
};

/// The points are too far apart for any noise of the ground.
struct EvenGroundNoise {
    float noise(VWGroundNoise, float2, float) const { return 0.5; }
};

/// The cells of the block left of a place in FarSeams::Table, or of the one right of it, whichever are wider.
static uint wider_cells(constant VWFarTile& tile, uint right, uint step) {
    const uint2 both(tile.cells[right - step], tile.cells[right]);
    const uint2 known = select(both, uint2(0), both > uint(VWFarWidestCells));
    return max(known.x, known.y);
}

/// Between blocks with other cells only the points are used that both have, so that there is no gap.
static uint2 shared_point(constant VWFarTile& tile, uint2 point) {
    const uint2 block = point / uint(VWFarCellsPerBlock);
    const uint2 in_block = point % uint(VWFarCellsPerBlock);
    // The first place within the tile is (1, 1).
    const uint right = (block.y + 1) * VWFarSeamsPerSide + block.x + 1;
    if (in_block.x == 0 && in_block.y != 0) {
        point.y -= in_block.y % wider_cells(tile, right, 1);
    } else if (in_block.y == 0 && in_block.x != 0) {
        point.x -= in_block.x % wider_cells(tile, right, VWFarSeamsPerSide);
    }
    return point;
}

/// Of the point `id` of a block; see FarMesh and VWFarBlock.
static uint2 point_of(uint id, uint block) {
    constexpr uint kLast = VWFarCellsPerBlock;
    const uint number = block % VWFarBlockSides;
    const uint2 first = uint2(number % VWFarBlocksPerSide, number / VWFarBlocksPerSide) * kLast;
    const uint i = id & ~uint(VWFarAlongSide | VWFarHangs);
    if ((id & VWFarAlongSide) == 0) {
        return first + uint2(i % (kLast + 1), i / (kLast + 1));
    }
    // The order of FarSeams::Side.
    const uint side = (block & ~uint(VWFarDeep)) / VWFarBlockSides;
    const uint across = side % 2 == 0 ? 0 : kLast;
    return first + (side < 2 ? uint2(i, across) : uint2(across, i));
}

vertex FarLandFragment far_land_vertex(uint id [[vertex_id]], uint instance [[instance_id]],
                                       ushort view [[amplification_id]],
                                       constant ushort* blocks [[buffer(VWBufferIndexVertices)]],
                                       constant VWFarTile& tile [[buffer(VWBufferIndexLand)]],
                                       constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]],
                                       texture2d<float> ground [[texture(VWTextureIndexPicture)]]) {
    const uint block = blocks[instance];
    const uint2 point = shared_point(tile, point_of(id, block));
    const float2 place = float2(point) / float(VWLandPointsPerSide - 1);
    const float3 world = piece_world(tile.piece, place, tile.lowest + ground.read(point).x * tile.height);
    const float3 from_eye = world - scene.views[view].eye_position;
    float hang = 0.0;
    if ((id & VWFarHangs) != 0) {
        // Deeper than finer land beside it can be. Elsewhere the gap is less than two pixels.
        constexpr float kDeepCells = 4.0;
        constexpr float kPixels = 3.0 / 1800.0;
        hang = (block & VWFarDeep) != 0 ? kDeepCells * tile.piece.metres_apart : kPixels * length(from_eye);
    }
    const float3 sun = scene.sun_direction;
    return {scene.views[view].projection_from_world * float4(world - tile.piece.up * hang, 1.0), place,
            world.xz + scene.ground_offset, below_clouds(world, sun, scene.clouds), half4(air_between(from_eye, sun)), 0, 0};
}

/// One look at the widest tiles of a ground, which show further away than any near land.
static GroundDetail far_detail(GroundTextures textures, VWGround ground, float2 place, half strength) {
    constexpr float kTilesPerMetre = 1.0 / 512.0;
    const float2 spot = place * kTilesPerMetre;
    const GroundDetail detail = ground_detail(ground, textures.detail.sample(textures.tiled, spot, ground));
    return {mix(half3(1.0h), detail.color, strength), detail.slope * strength};
}

fragment half4 far_land_fragment(FarLandFragment in [[stage_in]], GroundTextures textures, KeptClouds clouds,
                                 constant VWFarTile& tile [[buffer(VWBufferIndexLand)]],
                                 constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]],
                                 texture2d<float> ground [[texture(VWTextureIndexPicture)]]) {
    constexpr sampler smooth(filter::linear);
    constexpr float kPoints = VWLandPointsPerSide;
    const float3 land = ground.sample(smooth, (in.place * (kPoints - 1.0) + 0.5) / kPoints).xyz;
    const float3 level = piece_normal(tile.piece, in.place, (land.yz * 2.0 - 1.0) * VW_FAR_MOST_RISE);
    const float height = tile.lowest + land.x * tile.height - tile.piece.sea_height;
    const GroundMix mixed = ground_mix(EvenGroundNoise{}, 0.0, height, level.y);
    float3 color = 0.0;
    for (int i = 0; i < GroundMix::kKinds; ++i) {
        color += mixed.shares[i] * mixed.colors[i];
    }
    const half bare = half(mixed.shares[3]);
    const GroundDetail rock = far_detail(textures, VWGroundRock, in.pattern, 0.5h * bare);
    const GroundDetail soft = far_detail(textures, VWGroundWide, in.pattern, 0.6h * (1.0h - bare));
    const half2 slope = rock.slope + soft.slope;
    const half3 normal = normalize(half3(level) + half3(slope.x, 0.0h, slope.y));
    const half sunlight = half(sunlight_below(in.clouds, scene.clouds, clouds));
    const half3 light = daylight(normal, half3(scene.sun_direction), sunlight);
    return half4(half3(color) * rock.color * soft.color * light * in.air.w + in.air.xyz, 1.0h);
}
