#pragma once

#include "GroundMix.h"
#include "GroundTexture.h"

// What the land looks like at a place, from its height, its slope and the distance.

struct GroundSurface {
    half3 color;
    half3 normal;
};

/// Pixels that can do without some kinds or sizes of ground need fewer registers, so that the
/// chip works on more of them at once.
struct AllGround {
    static constant bool has_rock = true;
    static constant int sizes = GroundLevels::kCount;
};
/// Neither steep nor high.
struct SoftGround {
    static constant bool has_rock = false;
    static constant int sizes = GroundLevels::kCount;
};

/// Rock looks alike at any size, but its largest tiles only show faintly, as their cracks
/// are all of one size.
inline half rock_strength(int level) {
    return level < 2 ? 1.0h : 0.5h;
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
    half4 wide;
};

/// Adds one size of tiles to what a ground looks like.
inline void lay_on(thread GroundDetail& ground, GroundDetail tiles, half share) {
    ground.color *= metal::mix(half3(1.0h), tiles.color, share);
    ground.slope += share * tiles.slope;
}

/// Sand, grass, soil and snow are only uneven from further away: what the larger tiles show on them.
template <typename Kinds>
inline GroundDetail uneven_ground(thread const SoftTiles* tiles, GroundLevels levels, bool is_smooth) {
    GroundDetail ground{1.0h, 0.0h};
#pragma clang loop unroll(full)
    for (int i = 0; i < Kinds::sizes; ++i) {
        const int level = levels.levels[i];
        if (level > 0 && levels.shares[i] > 0.0h) {
            const half strength = is_smooth ? 0.4h : level == 1 ? 1.0h : 0.65h;
            lay_on(ground, ground_detail(VWGroundWide, tiles[i].wide), levels.shares[i] * strength);
        }
    }
    return ground;
}

/// A kind of soft ground with its own tiles on top of uneven_ground(). All kinds lie on the same sheets.
template <typename Kinds>
inline GroundDetail soft_ground(GroundTextures textures, VWGround kind, GroundDetail ground,
                                thread const SoftTiles* tiles, GroundLevels levels) {
#pragma clang loop unroll(full)
    for (int i = 0; i < Kinds::sizes; ++i) {
        const int level = levels.levels[i];
        if (level > 0 || levels.shares[i] <= 0.0h) {
            continue;
        }
        // From closer by, grass is only uneven, too.
        const VWGround texture = level < 0 && kind == VWGroundGrass ? VWGroundWide : kind;
        const half4 stored = read_stored(textures, texture, tiles[i].sheet.spot, tiles[i].sheet.patches);
        lay_on(ground, ground_detail(texture, stored), levels.shares[i] * (level < 0 ? 0.7h : 1.0h));
    }
    return ground;
}

/// The world seen along one of its axes, so that textures do not stretch on cliffs.
struct GroundView {
    float3 right;
    float3 up;
    half share;
};

/// The `normal` of what this gives only tells how it leans away from the normal of the land.
inline GroundSurface rock_ground(GroundTextures textures, GroundPlace place, GroundLevels levels, float3 normal) {
    // Mostly one view counts. Where rock turns from one to the next, both do, so no edge shows.
    float3 facing = metal::abs(normal);
    facing = metal::max(facing - metal::max3(facing.x, facing.y, facing.z) + 0.03, 0.0);
    facing /= facing.x + facing.y + facing.z;
    const GroundView views[] = {{float3(1, 0, 0), float3(0, 0, 1), half(facing.y)},
                                {float3(0, 0, 1), float3(0, 1, 0), half(facing.x)},
                                {float3(1, 0, 0), float3(0, 1, 0), half(facing.z)}};
    GroundSurface surface{1.0h, 0.0h};
#pragma clang loop unroll(full)
    for (int i = 0; i < GroundLevels::kCount; ++i) {
        const half share = levels.shares[i] * rock_strength(levels.levels[i]);
        if (share <= 0.0h) {
            continue;
        }
        half3 color = 0.0h;
#pragma clang loop unroll(full)
        for (const GroundView view : views) {
            if (view.share <= 0.0h) {
                continue;
            }
            const auto sheet = ground_sheet(textures, place, levels.levels[i], view.right, view.up);
            const auto detail = read_ground(textures, VWGroundRock, sheet.spot, sheet.patches);
            color += view.share * detail.color;
            surface.normal += share * view.share * (detail.slope.x * half3(view.right) + detail.slope.y * half3(view.up));
        }
        surface.color *= metal::mix(half3(1.0h), color, share);
    }
    return surface;
}

/// Kinds of ground on top of each other.
struct GroundPile {
    half3 color = 0.0h;
    half3 lean = 0.0h;
    half total = 0.0h;

    /// `share` is how much there is of it, and `average` its colour without any texture.
    void add(half share, half3 average, half3 look, half3 leans) {
        // Blades and stones are bright and stick out, so they cover their neighbour first.
        const half brightness = metal::dot(look, half3(0.33h));
        const half weight = share * share * (0.02h + brightness * brightness);
        color += weight * look * average;
        lean += weight * leans;
        total += weight;
    }
    void add(half share, half3 average, GroundDetail look) {
        add(share, average, look.color, half3(look.slope.x, 0.0h, look.slope.y));
    }
    /// The `normal` of what this gives only tells how it leans away from the normal of the land.
    [[nodiscard]] GroundSurface mixed() const {
        const half one = 1.0h / metal::max(total, 0.001h);
        return {color * one, lean * one};
    }
    [[nodiscard]] GroundSurface seen(half3 normal) const {
        const auto ground = mixed();
        return {ground.color, metal::normalize(normal + ground.normal)};
    }
};

/// What was worked out before. Without it the pixel does that itself.
struct KnownGround {
    /// The tiles of this level on soft ground, or of none.
    half4 wide = 0.0h;
    int wide_level = kCoarsestGroundLevel + 1;
};

/// A little of a kind does not show at all.
inline half shown_share(half share) {
    return metal::saturate(share * 1.04h - 0.02h);
}

/// `shares` is from ground_shares().
template <typename Kinds>
inline GroundPile ground_pile(GroundTextures textures, half4 shares, bool has_snow, KnownGround known,
                              GroundPlace place, float3 normal, float distance) {
    const GroundLevels levels = ground_levels(distance);
    const bool is_bare = Kinds::has_rock && shares.y >= 1.0h;
    // Once for all soft kinds, as the patches cost more than everything else. Bare rock needs none.
    SoftTiles tiles[Kinds::sizes];
#pragma clang loop unroll(full)
    for (int i = 0; i < Kinds::sizes; ++i) {
        if (is_bare || levels.shares[i] <= 0.0h) {
            continue;
        }
        if (levels.levels[i] == known.wide_level) {
            tiles[i].wide = known.wide;
            continue;
        }
        tiles[i].sheet = ground_sheet(textures, place, levels.levels[i], float3(1, 0, 0), float3(0, 0, 1));
        if (levels.levels[i] > 0) {
            tiles[i].wide = read_stored(textures, VWGroundWide, tiles[i].sheet.spot, tiles[i].sheet.patches);
        }
    }
    const float broad = shares.w;
    GroundPile pile;
    const half grass = shown_share(1.0h - shares.x - shares.y - shares.z);
    const half soil = shown_share(shares.x);
    if (grass > 0.0h || soil > 0.0h) {
        const auto uneven = uneven_ground<Kinds>(tiles, levels, false);
        if (grass > 0.0h) {
            pile.add(grass, half3(ground_color(VWGroundGrass, broad)),
                     soft_ground<Kinds>(textures, VWGroundGrass, uneven, tiles, levels));
        }
        if (soil > 0.0h) {
            pile.add(soil, half3(ground_color(VWGroundSoil, broad)),
                     soft_ground<Kinds>(textures, VWGroundSoil, uneven, tiles, levels));
        }
    }
    if (const half pale = shown_share(shares.z); pale > 0.0h) {
        const VWGround kind = has_snow ? VWGroundSnow : VWGroundSand;
        pile.add(pale, half3(ground_color(kind, broad)),
                 soft_ground<Kinds>(textures, kind, uneven_ground<Kinds>(tiles, levels, true), tiles, levels));
    }
    if (const half rock = shown_share(shares.y); rock > 0.0h) {
        // Where there can be none, the pictures still show a trace of that just beside it.
        const GroundSurface look = Kinds::has_rock ? rock_ground(textures, place, levels, normal)
                                                   : GroundSurface{1.0h, 0.0h};
        pile.add(rock, half3(ground_color(VWGroundRock, broad)), look.color, look.normal);
    }
    return pile;
}

template <typename Kinds>
inline GroundSurface ground_surface(GroundTextures textures, half4 shares, bool has_snow, KnownGround known,
                                    GroundPlace place, float3 normal, float distance) {
    return ground_pile<Kinds>(textures, shares, has_snow, known, place, normal, distance).seen(half3(normal));
}

/// The ground with nothing worked out before. `world` is in metres from the scene's origin, and
/// `across` and `down` tell how it changes from pixel to pixel.
inline GroundSurface ground_surface(GroundTextures textures, constant VWSceneUniforms& scene, float3 world,
                                    float3 across, float3 down, float3 normal, float distance) {
    const float height = world.y - scene.sea_level;
    const float4 shares = ground_shares(textures.noise, world.xz + scene.ground_offset, height, normal.y);
    return ground_surface<AllGround>(textures, half4(shares), lies_in_snow(height), {},
                                     {world, float3(scene.ground_offset.x, 0.0, scene.ground_offset.y), across, down},
                                     normal, distance);
}
