#include <metal_stdlib>

using namespace metal;

#include <VWClient/Map/MapShaderTypes.h>

struct MapAreaFragment {
    float4 position [[position]];
    /// In metres from the corner of the city.
    float2 place;
};

/// Land smaller than this many pixels becomes a dot of that size.
constant float kSmallest = 14.0;

static bool is_small(constant VWMapArea& area) {
    const float2 size = area.highest - area.lowest;
    return max(size.x, size.y) < kSmallest * area.pixel;
}

vertex MapAreaFragment map_area_vertex(uint id [[vertex_id]],
                                       constant VWMapArea& area [[buffer(VWMapBufferIndexArea)]],
                                       constant VWMapSheet& sheet [[buffer(VWMapBufferIndexSheet)]]) {
    const float2 corner = float2(id & 1, id >> 1);
    const float2 middle = 0.5 * (area.lowest + area.highest);
    const float2 place = is_small(area)
                             ? middle + (corner - 0.5) * (kSmallest + 2.0) * area.pixel
                             : mix(area.lowest, area.highest, corner);
    const float2 on_sheet = (area.city + area.along_x * place.x + area.along_z * place.y) / (0.5 * sheet.metres);
    return {float4(on_sheet.x, -on_sheet.y, 0.5, 1.0), place};
}

static bool has_tile(constant uint2* rows, int2 tile) {
    if (any(tile < 0) || any(tile > 63)) {
        return false;
    }
    const uint2 row = rows[tile.y];
    return ((tile.x < 32 ? row.x >> tile.x : row.y >> (tile.x - 32)) & 1) != 0;
}

/// Metres from a place inside to the nearest end of the land in `rows`, at most `farthest`.
static float distance_to_border(constant uint2* rows, float2 place, float size, float farthest) {
    const int2 tile = int2(floor(place / size));
    const float2 low = place - float2(tile) * size;
    const int reach = int(ceil(farthest / size));
    float nearest = farthest;
    for (int z = -reach; z <= reach; ++z) {
        for (int x = -reach; x <= reach; ++x) {
            if (!has_tile(rows, tile + int2(x, z))) {
                const float2 begin = float2(x, z) * size;
                nearest = min(nearest, length(max(max(begin - low, low - begin - size), 0.0)));
            }
        }
    }
    return nearest;
}

fragment float4 map_area_fragment(MapAreaFragment in [[stage_in]],
                                  constant VWMapArea& area [[buffer(VWMapBufferIndexArea)]]) {
    // In pixels. Where two of these areas meet, each draws half of the line.
    constexpr float kLine = 4.0;
    constexpr float kBand = 16.0;
    constexpr float kFarthestTiles = 10.0;
    const float3 color = area.is_shared ? float3(1.0, 0.72, 0.05) : float3(0.55, 0.16, 1.0);
    if (is_small(area)) {
        const float from_middle = length(in.place - 0.5 * (area.lowest + area.highest)) / area.pixel;
        const float alpha = 1.0 - smoothstep(0.5 * kSmallest - 0.5, 0.5 * kSmallest + 0.5, from_middle);
        const float rim = smoothstep(0.5 * kSmallest - 2.5, 0.5 * kSmallest - 1.5, from_middle);
        return float4(mix(color, float3(1.0), rim) * alpha, alpha);
    }
    if (!has_tile(area.rows, int2(floor(in.place / area.tile)))) {
        discard_fragment();
    }
    const float farthest = min(kBand * area.pixel, kFarthestTiles * area.tile);
    const float to_end = distance_to_border(area.rows, in.place, area.tile, farthest);
    const float to_others = distance_to_border(area.own_rows, in.place, area.tile, farthest);
    const float line = min(to_end / area.pixel + 0.5 * kLine, to_others / area.pixel);
    const float band = 1.0 - smoothstep(0.0, farthest, to_end);
    const float alpha = mix(1.0, 0.12 + 0.3 * band, smoothstep(kLine - 0.5, kLine + 0.5, line));
    return float4(color * alpha, alpha);
}
