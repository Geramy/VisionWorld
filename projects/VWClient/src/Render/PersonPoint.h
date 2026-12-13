#pragma once

#include <VWClient/Render/PeopleShaderTypes.h>
#include <VWClient/Render/ShaderTypes.h>

#include <metal_stdlib>

#include "PeoplePictures.h"
#include "PersonDye.h"

// What all ways of drawing a person share: one point of somebody, and its color.

struct PersonFragment {
    float4 position [[position]];
    float3 world;
    float3 normal;
    float2 uv;
    /// A color, or for skin how wet, how oily and how thin it is; see is_marked().
    float3 tint;
    /// As in VWPerson, for this part.
    float4 dye [[flat]];
    float3 growth [[flat]];
    float shade;
    uint surface [[flat]];
    float presence [[flat]];
    float sunlight [[flat]];
    uint view [[flat]];
    uint layer [[render_target_array_index]];
    uint viewport [[viewport_array_index]];
};

/// Whether the points of a surface say what kind of skin they are, and not which color.
static inline bool is_marked(constant VWPersonSurface& surface) {
    return surface.kind == VWPersonSkin && surface.color.shelf != VWPeopleNoPicture;
}

/// Tilts a normal by the slopes of a picture. The skin of the picture is found from how
/// it changes from pixel to pixel, which saves a tangent at each point.
struct PictureAxes {
    float3 normal;
    float3 along_u;
    float3 along_v;

    PictureAxes(float3 straight, float3 world, float2 uv) : normal(straight), along_u(0.0), along_v(0.0) {
        // dfdy goes down the screen. The other way round everything bulges inwards.
        const float3 across = metal::cross(normal, metal::dfdy(world));
        const float3 down = metal::cross(metal::dfdx(world), normal);
        const float3 u = across * metal::dfdx(uv.x) + down * metal::dfdy(uv.x);
        const float3 v = across * metal::dfdx(uv.y) + down * metal::dfdy(uv.y);
        const float size = metal::max(metal::dot(u, u), metal::dot(v, v));
        if (size > 0.0) {
            along_u = u / metal::sqrt(size);
            along_v = v / metal::sqrt(size);
        }
    }

    float3 tilted(float2 slope) const {
        const float upright = metal::sqrt(metal::saturate(1.0 - metal::dot(slope, slope)));
        return metal::normalize(along_u * slope.x - along_v * slope.y + normal * upright);
    }
};

static inline float4 color_of(PersonFragment in, constant VWPersonSurface& surface, PersonTextures textures) {
    const float3 color_tint = is_marked(surface) ? float3(1.0) : in.tint;
    float4 color = float4(color_tint, 1.0);
    if (surface.color.shelf != VWPeopleNoPicture) {
        color *= textures.shelves[surface.color.shelf].sample(kPicture, in.uv, surface.color.layer);
    }
    if (in.dye.w > 0.0) {
        const PersonDye dye = {surface.usual, in.dye.rgb};
        color.rgb = surface.kind == VWPersonSkin
                        ? dye.skin(color.rgb, color_tint * blurred(textures, surface.color, in.uv).rgb, in.growth,
                                   is_marked(surface) ? in.tint.x : 0.0, is_marked(surface) ? in.tint.z : 0.0)
                    : surface.kind == VWPersonWet ? dye.eyes(color.rgb, in.uv)
                                                  : dye.hair(color.rgb);
    }
    return color;
}
