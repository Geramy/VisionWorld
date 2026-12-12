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

/// Rock looks alike at any size. Soft ground is only uneven, from further away and, for
/// grass, also from closer by.
inline GroundSight ground_sight(VWGround ground, int level) {
    if (ground == VWGroundRock || level == 0) {
        return {ground, 1.0};
    }
    if (level > 0) {
        const bool is_smooth = ground == VWGroundSand || ground == VWGroundSnow;
        return {VWGroundWide, is_smooth ? 0.4 : level == 1 ? 1.0 : 0.65};
    }
    return {ground == VWGroundGrass ? VWGroundWide : ground, 0.7};
}

/// The world seen along one of its axes, so that textures do not stretch on cliffs.
struct GroundView {
    float3 right;
    float3 up;
    float share;
};

/// Colour and normal of one kind of ground at one place.
inline GroundSurface ground_layer(GroundTextures textures, VWGround ground, float3 world, float3 offset,
                                  float3 across, float3 down, float3 normal, GroundLevels levels) {
    float3 facing = metal::abs(normal);
    const bool is_steep_kind = ground == VWGroundRock;
    // The largest part of a direction is never below 0.577, so one view always counts.
    facing = is_steep_kind ? metal::max(facing - 0.55, 0.0) : float3(0, 1, 0);
    facing /= facing.x + facing.y + facing.z;
    const GroundView views[] = {{float3(1, 0, 0), float3(0, 0, 1), facing.y},
                                {float3(0, 0, 1), float3(0, 1, 0), facing.x},
                                {float3(1, 0, 0), float3(0, 1, 0), facing.z}};
    GroundSurface surface{1.0, normal};
    for (int i = 0; i < GroundLevels::kCount; ++i) {
        const int level = levels.levels[i];
        const GroundSight sight = ground_sight(ground, level);
        const float share = levels.shares[i] * sight.strength;
        if (share <= 0.0) {
            continue;
        }
        const float per_metre = metal::exp2(-3.0 * float(level)) / kGroundTileMetres;
        const float period = metal::max(float(VWGroundPeriodMetres) * 0.5 * per_metre, 1.0);
        float3 color = 0.0;
        for (const GroundView view : views) {
            if (view.share <= 0.0) {
                continue;
            }
            const auto flat = [&](float3 v) {
                return float2(metal::dot(v, view.right), metal::dot(v, view.up)) * per_metre;
            };
            // Whole tiles are left out, as large numbers cannot hold fine places.
            const GroundSpot spot{flat(world) + metal::fract(flat(offset)), flat(across), flat(down)};
            const auto detail = read_ground(textures, sight.texture, spot,
                                            ground_patches(flat(world + offset), period));
            color += view.share * detail.color;
            surface.normal += share * view.share * (detail.slope.x * view.right + detail.slope.y * view.up);
        }
        surface.color *= metal::mix(1.0, color, share);
    }
    return surface;
}

/// `world` is in metres from the scene's origin, and `across` and `down` tell how it
/// changes from pixel to pixel.
inline GroundSurface ground_surface(GroundTextures textures, constant VWSceneUniforms& scene, float3 world,
                                    float3 across, float3 down, float3 normal, float distance) {
    const float3 offset = float3(scene.ground_offset.x, 0.0, scene.ground_offset.y);
    const GroundMix mixed = ground_mix(world.xz + scene.ground_offset, world.y - scene.sea_level, normal.y);
    const GroundLevels levels = ground_levels(distance);
    GroundSurface surface{0.0, 0.0};
    float total = 0.0;
    for (int i = 0; i < GroundMix::kKinds; ++i) {
        const float share = metal::saturate(mixed.shares[i] * 1.04 - 0.02);
        if (share <= 0.0) {
            continue;
        }
        const auto layer = ground_layer(textures, mixed.kinds[i], world, offset, across, down, normal, levels);
        // Blades and stones are bright and stick out, so they cover their neighbour first.
        const float brightness = metal::dot(layer.color, float3(0.33));
        const float weight = share * share * (0.02 + brightness * brightness);
        surface.color += weight * layer.color * mixed.colors[i];
        surface.normal += weight * layer.normal;
        total += weight;
    }
    return {surface.color / total, metal::normalize(surface.normal)};
}
