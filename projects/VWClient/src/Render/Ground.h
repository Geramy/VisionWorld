#pragma once

#include "GroundMix.h"
#include "GroundTexture.h"

// What the land looks like at a place, from its height, its slope and the distance.

struct GroundSurface {
    float3 color;
    float3 normal;
};

/// What a kind of ground looks like at one level: its texture, and how strongly that shows.
struct GroundSight {
    VWGround texture;
    float strength;
};

/// Rock looks alike at any size, but its largest tiles only show faintly, as their cracks
/// are all of one size. Soft ground is only uneven, from further away and, for grass, also
/// from closer by.
inline GroundSight ground_sight(VWGround ground, int level) {
    if (ground == VWGroundRock) {
        return {ground, level < 2 ? 1.0 : 0.5};
    }
    if (level == 0) {
        return {ground, 1.0};
    }
    if (level > 0) {
        const bool is_smooth = ground == VWGroundSand || ground == VWGroundSnow;
        return {VWGroundWide, is_smooth ? 0.4 : level == 1 ? 1.0 : 0.65};
    }
    return {ground == VWGroundGrass ? VWGroundWide : ground, 0.7};
}

/// The place of a pixel, in metres from the scene's origin, and how it changes from pixel
/// to pixel. `offset` leads from the origin to where the pattern begins.
struct GroundPlace {
    float3 world;
    float3 offset;
    float3 across;
    float3 down;
};

/// Tiles of one level, laid on the world seen along one of its axes.
struct GroundSheet {
    GroundSpot spot;
    GroundPatches patches;
};

/// As it is stored; see ground_detail().
inline float4 read_stored(GroundTextures textures, VWGround ground, GroundSheet sheet) {
    return read_stored(textures, ground, sheet.spot, sheet.patches);
}

/// `right` and `up` are the axes of the sheet.
inline GroundSheet ground_sheet(GroundTextures textures, GroundPlace place, int level, float3 right, float3 up) {
    const float per_metre = metal::exp2(-3.0 * float(level)) / kGroundTileMetres;
    const auto flat = [&](float3 v) { return float2(metal::dot(v, right), metal::dot(v, up)) * per_metre; };
    // Whole tiles are left out, as large numbers cannot hold fine places.
    return {{flat(place.world) + metal::fract(flat(place.offset)), flat(place.across), flat(place.down)},
            ground_patches(textures.noise, level, flat(place.world + place.offset),
                           float(VWGroundPeriodMetres) * per_metre)};
}

/// One size of tiles on soft ground.
struct SoftTiles {
    GroundSheet sheet;
    /// Larger tiles are the same for all soft kinds, so they are read here already; see read_stored().
    float4 wide;
};

/// Sand, grass, soil and snow, which lie on the same sheets.
inline GroundSurface soft_ground(GroundTextures textures, VWGround ground, thread const SoftTiles* tiles,
                                 GroundLevels levels, float3 normal) {
    GroundSurface surface{1.0, normal};
#pragma clang loop unroll(full)
    for (int i = 0; i < GroundLevels::kCount; ++i) {
        const GroundSight sight = ground_sight(ground, levels.levels[i]);
        const float share = levels.shares[i] * sight.strength;
        if (share <= 0.0) {
            continue;
        }
        const float4 stored = levels.levels[i] > 0 ? tiles[i].wide
                                                   : read_stored(textures, sight.texture, tiles[i].sheet);
        const auto detail = ground_detail(sight.texture, stored);
        surface.color *= metal::mix(1.0, detail.color, share);
        surface.normal += share * float3(detail.slope.x, 0.0, detail.slope.y);
    }
    return surface;
}

/// The world seen along one of its axes, so that textures do not stretch on cliffs.
struct GroundView {
    float3 right;
    float3 up;
    float share;
};

inline GroundSurface rock_ground(GroundTextures textures, GroundPlace place, GroundLevels levels, float3 normal) {
    // Mostly one view counts. Where rock turns from one to the next, both do, so no edge shows.
    float3 facing = metal::abs(normal);
    facing = metal::max(facing - metal::max3(facing.x, facing.y, facing.z) + 0.03, 0.0);
    facing /= facing.x + facing.y + facing.z;
    const GroundView views[] = {{float3(1, 0, 0), float3(0, 0, 1), facing.y},
                                {float3(0, 0, 1), float3(0, 1, 0), facing.x},
                                {float3(1, 0, 0), float3(0, 1, 0), facing.z}};
    GroundSurface surface{1.0, normal};
#pragma clang loop unroll(full)
    for (int i = 0; i < GroundLevels::kCount; ++i) {
        const float share = levels.shares[i] * ground_sight(VWGroundRock, levels.levels[i]).strength;
        if (share <= 0.0) {
            continue;
        }
        float3 color = 0.0;
#pragma clang loop unroll(full)
        for (const GroundView view : views) {
            if (view.share <= 0.0) {
                continue;
            }
            const auto sheet = ground_sheet(textures, place, levels.levels[i], view.right, view.up);
            const auto detail = read_ground(textures, VWGroundRock, sheet.spot, sheet.patches);
            color += view.share * detail.color;
            surface.normal += share * view.share * (detail.slope.x * view.right + detail.slope.y * view.up);
        }
        surface.color *= metal::mix(1.0, color, share);
    }
    return surface;
}

/// How much a kind covers its neighbours: blades and stones are bright and stick out.
inline float ground_weight(float share, float3 color) {
    const float brightness = metal::dot(color, float3(0.33));
    return share * share * (0.02 + brightness * brightness);
}

/// What was worked out before. Without it the pixel does that itself.
struct KnownGround {
    /// The tiles of this level on soft ground, or of none.
    float4 wide = 0.0;
    int wide_level = kCoarsestGroundLevel + 1;
};

inline GroundSurface ground_surface(GroundTextures textures, GroundMix mixed, KnownGround known, GroundPlace place,
                                    float3 normal, float distance) {
    const GroundLevels levels = ground_levels(distance);
    // Once for all soft kinds, as the patches cost more than everything else. Bare rock needs none.
    SoftTiles tiles[GroundLevels::kCount];
#pragma clang loop unroll(full)
    for (int i = 0; i < GroundLevels::kCount; ++i) {
        if (mixed.shares[3] >= 1.0 || levels.shares[i] <= 0.0) {
            continue;
        }
        if (levels.levels[i] == known.wide_level) {
            tiles[i].wide = known.wide;
            continue;
        }
        tiles[i].sheet = ground_sheet(textures, place, levels.levels[i], float3(1, 0, 0), float3(0, 0, 1));
        if (levels.levels[i] > 0) {
            tiles[i].wide = read_stored(textures, VWGroundWide, tiles[i].sheet);
        }
    }
    GroundSurface surface{0.0, 0.0};
    float total = 0.0;
#pragma clang loop unroll(full)
    for (int i = 0; i < GroundMix::kKinds; ++i) {
        const float share = metal::saturate(mixed.shares[i] * 1.04 - 0.02);
        if (share <= 0.0) {
            continue;
        }
        const auto layer = mixed.kinds[i] == VWGroundRock
                               ? rock_ground(textures, place, levels, normal)
                               : soft_ground(textures, mixed.kinds[i], tiles, levels, normal);
        // Blades and stones are bright and stick out, so they cover their neighbour first.
        const float brightness = metal::dot(layer.color, float3(0.33));
        const float weight = share * share * (0.02 + brightness * brightness);
        surface.color += weight * layer.color * mixed.colors[i];
        surface.normal += weight * layer.normal;
        total += weight;
    }
    return {surface.color / total, metal::normalize(surface.normal)};
}

/// The ground with nothing worked out before. `world` is in metres from the scene's origin, and
/// `across` and `down` tell how it changes from pixel to pixel.
inline GroundSurface ground_surface(GroundTextures textures, constant VWSceneUniforms& scene, float3 world,
                                    float3 across, float3 down, float3 normal, float distance) {
    const GroundMix mixed =
        ground_mix(textures.noise, world.xz + scene.ground_offset, world.y - scene.sea_level, normal.y);
    return ground_surface(textures, mixed, {},
                          {world, float3(scene.ground_offset.x, 0.0, scene.ground_offset.y), across, down}, normal,
                          distance);
}
