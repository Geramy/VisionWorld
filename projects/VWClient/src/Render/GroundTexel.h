#pragma once

#include "Ground.h"

// The look of the land in two parts: what can be worked out once and kept in pictures, and
// the fine detail that such pictures are too coarse for. The first part knows nothing of the
// eye, the light or the distance.

/// A place on the land.
struct GroundSite {
    /// In metres, from where the pattern of the ground begins.
    float3 place;
    float height_above_sea;
    float3 normal;
};

/// What a picture can hold of the ground.
struct GroundTexel {
    /// Before any light.
    float3 color;
    /// To add to the normal of the land.
    float3 lean;
    /// The two kinds that there is most of, and how much the second counts beside the first, up to 0.5.
    VWGround kind;
    VWGround second_kind;
    float second_share;
};

/// What to multiply the colour of a texel with, and what to add to its lean.
struct GroundFine {
    float3 color;
    float3 lean;
};

/// The largest tiles that blur in a picture whose points lie so far apart. ground_texel()
/// leaves them and all smaller ones out, and ground_fine() adds them.
inline int finest_kept_level(float texel_metres) {
    constexpr float kPointsPerTile = 1024.0;
    const float tile = 0.9 * texel_metres * kPointsPerTile / kGroundTileMetres;
    return int(metal::ceil(metal::log2(tile) / 3.0));
}

/// How much a kind covers its neighbours: blades and stones are bright and stick out.
inline float ground_weight(float share, float3 color) {
    const float brightness = metal::dot(color, float3(0.33));
    return share * share * (0.02 + brightness * brightness);
}

/// The ground at one point of a picture whose points lie `texel_metres` apart.
inline GroundTexel ground_texel(GroundTextures textures, GroundSite site, float texel_metres) {
    // How far away a picture with points of this size is on average, in points.
    constexpr float kSeenFromTexels = 300.0;
    const int finest = finest_kept_level(texel_metres);
    GroundLevels levels = ground_levels(kSeenFromTexels * texel_metres);
#pragma clang loop unroll(full)
    for (int i = 0; i < GroundLevels::kCount; ++i) {
        levels.shares[i] = levels.levels[i] >= finest ? levels.shares[i] : 0.0;
    }
    // Seen along each axis of the world these two span a point of about the right size.
    const GroundPlace place{site.place, 0.0, texel_metres * float3(1.0, -0.5, -0.5),
                            texel_metres * float3(0.0, 0.866, -0.866)};
    const GroundMix mixed = ground_mix(textures.noise, site.place.xz, site.height_above_sea, site.normal.y);
    GroundSheet sheets[GroundLevels::kCount];
#pragma clang loop unroll(full)
    for (int i = 0; i < GroundLevels::kCount; ++i) {
        if (mixed.shares[3] < 1.0 && levels.shares[i] > 0.0) {
            sheets[i] = ground_sheet(textures, place, levels.levels[i], float3(1, 0, 0), float3(0, 0, 1));
        }
    }
    float3 color = 0.0;
    float3 normal = 0.0;
    float total = 0.0;
    int first = 0;
    int second = 1;
    float most[] = {0.0, 0.0};
#pragma clang loop unroll(full)
    for (int i = 0; i < GroundMix::kKinds; ++i) {
        const float share = metal::saturate(mixed.shares[i] * 1.04 - 0.02);
        if (share > most[0]) {
            second = first;
            most[1] = most[0];
            first = i;
            most[0] = share;
        } else if (share > most[1]) {
            second = i;
            most[1] = share;
        }
        if (share <= 0.0) {
            continue;
        }
        const auto layer = mixed.kinds[i] == VWGroundRock
                               ? rock_ground(textures, place, levels, site.normal)
                               : soft_ground(textures, mixed.kinds[i], sheets, levels, site.normal);
        const float weight = ground_weight(share, layer.color);
        color += weight * layer.color * mixed.colors[i];
        normal += weight * layer.normal;
        total += weight;
    }
    return {color / total, normal / total - site.normal, mixed.kinds[first],
            most[1] > 0.0 ? mixed.kinds[second] : mixed.kinds[first], most[1] / (most[0] + most[1])};
}

/// The same for one kind of ground.
inline GroundFine fine_ground(GroundTextures textures, VWGround ground, GroundPlace place, GroundLevels levels,
                              float3 normal) {
    // Rock is seen along the axis that it faces most.
    const float3 facing = metal::abs(normal);
    const bool is_side = ground == VWGroundRock && facing.y < metal::max(facing.x, facing.z);
    const float3 right = is_side && facing.x > facing.z ? float3(0, 0, 1) : float3(1, 0, 0);
    const float3 up = is_side ? float3(0, 1, 0) : float3(0, 0, 1);
    GroundFine fine{1.0, 0.0};
#pragma clang loop unroll(full)
    for (int i = 0; i < GroundLevels::kCount; ++i) {
        const GroundSight sight = ground_sight(ground, levels.levels[i]);
        const float share = levels.shares[i] * sight.strength;
        if (share <= 0.0) {
            continue;
        }
        const auto sheet = ground_sheet(textures, place, levels.levels[i], right, up);
        const auto detail = read_ground(textures, sight.texture, sheet.spot, sheet.patches);
        fine.color *= metal::mix(1.0, detail.color, share);
        fine.lean += share * (detail.slope.x * right + detail.slope.y * up);
    }
    return fine;
}

/// What the picture that the kinds were read from leaves out; its points lie `texel_metres`
/// apart. Together both look the same for every picture, so they need no blend where one ends.
/// `normal` is that of the land, and `distance` is how far the eye is.
inline GroundFine ground_fine(GroundTextures textures, VWGround kind, VWGround second_kind, float second_share,
                              GroundPlace place, float3 normal, float distance, float texel_metres) {
    const int finest = finest_kept_level(texel_metres);
    GroundLevels levels = ground_levels(distance);
#pragma clang loop unroll(full)
    for (int i = 0; i < GroundLevels::kCount; ++i) {
        levels.shares[i] = levels.levels[i] < finest ? levels.shares[i] : 0.0;
    }
    const GroundFine first = fine_ground(textures, kind, place, levels, normal);
    if (second_share < 0.02) {
        return first;
    }
    // The picture has the colour of both together. Here blades and stones cover their neighbour.
    const GroundFine second = fine_ground(textures, second_kind, place, levels, normal);
    const float2 even = metal::pow(float2(1.0 - second_share, second_share), 2.0);
    const float2 weights(ground_weight(1.0 - second_share, first.color), ground_weight(second_share, second.color));
    const float3 color = ground_color(kind, 0.5);
    const float3 second_color = ground_color(second_kind, 0.5);
    const float3 kept = (even.x * color + even.y * second_color) / (even.x + even.y);
    const float sum = weights.x + weights.y;
    return {(weights.x * first.color * color + weights.y * second.color * second_color) / (sum * kept),
            (weights.x * first.lean + weights.y * second.lean) / sum};
}
