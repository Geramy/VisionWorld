#include <VWClient/Render/PeopleShaderTypes.h>

#include "Noise.h"

using namespace metal;

// Places go from 0 to 1 over the picture, which repeats after VW_SKIN_RELIEF_METRES.

/// How far a point is from the nearest and the second nearest of points strewn evenly.
static float2 nearest_two(float2 point, float period, float seed) {
    const float2 cell = floor(point);
    float2 nearest = 8.0;
    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            const float2 other = cell + float2(x, y);
            const float2 place = other - period * floor(other / period) + seed;
            const float2 strewn = other + float2(hash(place), hash(place + 71.0));
            const float away = distance(point, strewn);
            nearest = away < nearest.x ? float2(away, nearest.x) : float2(nearest.x, min(nearest.y, away));
        }
    }
    return nearest;
}

/// Skin is cut into little plates by lines that cross each other.
static float plates(float2 place, float cells, float seed) {
    const float2 near = nearest_two(place * cells, cells, seed);
    return smoothstep(0.0, 0.42, near.y - near.x);
}

/// Deep in few places, hardly there in many.
static float pores(float2 place, float cells) {
    const float away = nearest_two(place * cells, cells, 23.0).x;
    const float depth = 0.25 + 0.75 * repeating_noise(place * cells * 0.5, cells * 0.5);
    return depth * (1 - smoothstep(0.06, 0.30, away));
}

/// 0 in the deepest pore and about 1 on a plate.
static float height_at(float2 place) {
    const float2 bend = float2(repeating_noise(place * 9.0, 9.0), repeating_noise(place * 9.0 + 4.0, 9.0));
    const float2 moved = place + bend * 0.05;
    const float lines = 0.17 * plates(moved, 58.0, 0.0) + 0.15 * plates(moved, 104.0, 11.0);
    const float uneven = 0.22 * repeating_noise(place * 26.0, 26.0) + 0.20 * repeating_noise(place * 61.0, 61.0);
    return lines * (0.4 + 0.9 * bend.x) + uneven + 0.40 - 0.50 * pores(place, 38.0);
}

/// Writes which way skin is tilted, how high it lies, and where more blood shines through.
kernel void skin_relief(texture2d<float, access::write> relief [[texture(0)]],
                        uint2 pixel [[thread_position_in_grid]]) {
    const float side = relief.get_width();
    if (pixel.x >= relief.get_width() || pixel.y >= relief.get_height()) {
        return;
    }
    const float2 place = (float2(pixel) + 0.5) / side;
    const float step = 1.0 / side;
    const float here = height_at(place);
    const float2 rise = float2(height_at(place + float2(step, 0.0)), height_at(place + float2(0.0, step))) - here;
    // As in pictures of slopes, whose second number points up.
    const float2 slope = clamp(rise * float2(-1.5, 1.5), -1.0, 1.0);
    // Around 0.5 on average, so that it changes nobody's color.
    const float blood = -0.084 + 0.5 * repeating_noise(place * 5.0, 5.0) + 0.3 * repeating_noise(place * 11.0 + 3.0, 11.0) +
                        0.2 * repeating_noise(place * 27.0, 27.0);
    relief.write(float4(slope * 0.5 + 0.5, saturate(here), blood), pixel);
}
