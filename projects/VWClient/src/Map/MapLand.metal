#include <VWClient/Map/MapShaderTypes.h>
#include <VWClient/Render/ShaderTypes.h>

#include <metal_stdlib>

#include "../Render/GroundMix.h"
#include "../Render/LandPiece.h"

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
                                       constant VWLandPiece& piece [[buffer(VWMapBufferIndexPiece)]],
                                       constant VWMapSheet& sheet [[buffer(VWMapBufferIndexSheet)]]) {
    const device auto& in = points[id];
    const float2 place = float2(id % VWLandPointsPerSide, id / VWLandPointsPerSide) /
                         float(VWLandPointsPerSide - 1);
    const PiecePoint point = piece_point(piece, place, in.height, float2(in.rise_x, in.rise_z));
    return map_land(point.world, -point.normal.xz / point.normal.y, sheet);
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

/// `river` is how far a river or a lake stands above the ground, below 0 where it is dry.
static float4 map_ground(float2 place, float height_above_sea, float2 rise, float steeper, float river) {
    const float3 normal = normalize(float3(-rise.x * steeper, 1.0, -rise.y * steeper));
    const float3 light = normalize(float3(-1.0, 1.3, -1.0));
    const float relief = saturate(dot(normal, light)) / light.y;

    const float upright = rsqrt(1.0 + length_squared(rise));
    const float3 land = dry_color(place, height_above_sea, upright) * mix(0.3, 1.0, relief);
    const float deep = smoothstep(0.0, 14.0, -height_above_sea);
    const float3 water = mix(float3(0.10, 0.36, 0.42), float3(0.015, 0.10, 0.21), deep);
    const float3 dry = mix(land, float3(0.10, 0.36, 0.42), smoothstep(-0.3, 0.1, river));
    return float4(mix(water, dry, smoothstep(-0.2, 0.2, height_above_sea)), 1.0);
}

fragment float4 map_land_fragment(MapLandFragment in [[stage_in]]) {
    return map_ground(in.place, in.height_above_sea, in.rise, 3.0, -1.0);
}

// The land seen from far above, from the heights in a tile of the overview.

struct MapTileFragment {
    float4 position [[position]];
    /// From 0 to 1 over the tile.
    float2 place;
};

vertex MapTileFragment map_tile_vertex(uint id [[vertex_id]],
                                       constant VWMapTile& tile [[buffer(VWMapBufferIndexTile)]],
                                       constant VWMapSheet& sheet [[buffer(VWMapBufferIndexSheet)]]) {
    const float2 place = float2(id & 1, id >> 1);
    const float2 from_middle = piece_point(tile.piece, place, 0.0, 0.0).world.xz / (0.5 * sheet.metres);
    return {float4(from_middle.x, -from_middle.y, 0.5, 1.0), place};
}

fragment float4 map_tile_fragment(MapTileFragment in [[stage_in]],
                                  constant VWMapTile& tile [[buffer(VWMapBufferIndexTile)]],
                                  constant VWMapSheet& sheet [[buffer(VWMapBufferIndexSheet)]],
                                  texture2d<float> heights [[texture(VWTextureIndexPicture)]]) {
    constexpr sampler smooth(filter::linear, address::clamp_to_edge);
    const float last = float(heights.get_width() - 1);
    // Every height lies in the middle of its pixel. Slopes are measured over two steps,
    // or one at the edge of the tile.
    const auto sample = [&](float2 step) {
        return heights.sample(smooth, (clamp(step, 0.0, last) + 0.5) / (last + 1.0)).r;
    };
    const auto height_at = [&](float2 step) {
        if (tile.spread == 0.0) {
            return sample(step);
        }
        float sum = 0.0;
        for (int z = -1; z <= 1; ++z) {
            for (int x = -1; x <= 1; ++x) {
                sum += sample(step + float2(x, z) * tile.spread);
            }
        }
        return sum / 9.0;
    };
    const float2 here = in.place * last;
    const float2 low = max(here - 1.0, 0.0);
    const float2 high = min(here + 1.0, last);
    const float2 rise = float2(height_at(float2(high.x, here.y)) - height_at(float2(low.x, here.y)),
                               height_at(float2(here.x, high.y)) - height_at(float2(here.x, low.y))) /
                        ((high - low) * tile.piece.metres_apart);
    const float3 normal = piece_point(tile.piece, in.place, 0.0, rise).normal;
    // The same spot of noise everywhere, as from here it would only be specks.
    return map_ground(float2(0.0), height_at(here) - tile.piece.sea_height, -normal.xz / normal.y,
                      tile.steeper, heights.sample(smooth, (here + 0.5) / (last + 1.0)).g);
}
