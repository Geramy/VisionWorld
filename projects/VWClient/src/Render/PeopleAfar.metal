#include "PersonDye.h"
#include "PersonLight.h"
#include "PersonPose.h"
#include "PeoplePictures.h"

#include <VWClient/Render/ShaderTypes.h>

using namespace metal;

// People from some metres on, where a triangle covers few pixels. Dyes and light are worked
// out at its corners, and each pixel only reads the picture. The light is handed over as what
// to make of the picture, so that its stripes, seams and eyes stay as sharp as from near.

struct AfarFragment {
    float4 position [[position]];
    float2 uv;
    /// The picture is multiplied by `light`, and `added` is what is mirrored on top of it.
    half3 light;
    half3 added;
    half presence [[flat]];
    ushort surface [[flat]];
    /// Of dyed hair, whose picture only says how light or dark each strand is.
    bool is_grey [[flat]];
    uint layer [[render_target_array_index]];
    uint viewport [[viewport_array_index]];
};

/// What one corner looks like before light falls on it.
struct AfarColor {
    float3 color;
    /// How much of it follows the picture from pixel to pixel.
    float detail = 1.0;
    bool is_dyed_hair = false;

    /// As color_of() in PersonPoint.h has it for a pixel. `picture` is blurred.
    AfarColor(const device VWPersonPoint& in, float3 picture, float2 uv, constant VWPersonSurface& surface,
              const device VWPerson& person) {
        const float3 tint = float3(in.tint[0], in.tint[1], in.tint[2]) / 255.0;
        const bool is_marked = surface.kind == VWPersonSkin && surface.color.shelf != VWPeopleNoPicture;
        color = is_marked ? picture : picture * tint * tint;
        const float4 dye = person.dyes[surface.part];
        if (dye.w == 0.0) {
            color *= is_marked ? float3(1.0) : dye.rgb;
            return;
        }
        const PersonDye way = {surface.usual, dye.rgb};
        const float3 marks = is_marked ? 1.0 - tint : float3(0.0);
        if (surface.kind == VWPersonSkin) {
            // Short hair is far darker in the picture than the skin beside it, so a share of
            // the picture would shine on that skin.
            detail = 1.0 - way.grown(color);
            color = way.skin(color, color, person.growth, marks.x, marks.z);
        } else if (surface.kind == VWPersonWet) {
            color = way.eyes(color, uv);
        } else {
            const float strands = way.strands() * PersonDye::brightness(tint * tint);
            const float whole = 1.0 - way.strands() + strands;
            color = dye.rgb * whole;
            detail = strands / whole;
            is_dyed_hair = true;
        }
    }
};

vertex AfarFragment person_afar_vertex(uint id [[vertex_id]], uint instance [[instance_id]],
                                       ushort view [[amplification_id]],
                                       const device VWPersonPoint* points [[buffer(VWPeopleBufferPoints)]],
                                       const device VWPerson* people [[buffer(VWPeopleBufferPeople)]],
                                       const device VWPersonBone* bones [[buffer(VWPeopleBufferBones)]],
                                       const device uint* starts [[buffer(VWPeopleBufferStarts)]],
                                       const device VWPersonMove* moves [[buffer(VWPeopleBufferMoves)]],
                                       const device float* shapes [[buffer(VWPeopleBufferShapes)]],
                                       constant VWPersonBody& body [[buffer(VWPeopleBufferBody)]],
                                       constant VWPersonSurface* surfaces [[buffer(VWPeopleBufferSurfaces)]],
                                       constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]],
                                       PersonTextures textures) {
    const device auto& in = points[id];
    const device auto& person = people[instance];
    constant auto& surface = surfaces[in.surface];
    const PosedPoint posed{in, body, bones + person.first_bone,
                           moved_by_shapes(id - body.first_point, body, starts, moves, shapes + person.first_shape)};
    AfarFragment out;
    out.position = scene.views[view].projection_from_world * float4(posed.world, 1.0);
    out.uv = float2(in.uv[0], in.uv[1]) / 65535.0;

    // Nothing is darker, as the share below would have no end.
    const float3 picture = max(blurred(textures, surface.color, out.uv).rgb, 0.004);
    const float3 from_eye = posed.world - scene.views[view].eye_position;
    const AfarColor own{in, picture, out.uv, surface, person};
    // The mirrored sun in an eye is smaller than any triangle and would fill all of it.
    const float roughness = surface.kind == VWPersonWet ? 0.6 : surface.roughness;
    const float3 to_eye = -normalize(from_eye);
    // Strands and hems that clearly show their inside. Others are only just past the edge.
    const bool is_inside = surface.kind != VWPersonSkin && dot(posed.normal, to_eye) < -0.4;
    const PersonLight light = {is_inside ? -posed.normal : posed.normal, to_eye, scene.sun_direction, person.sunlight,
                               float(in.shade) / 255.0, roughness};
    const auto seen = [&](float3 color) {
        return through_air(light.on(color, surface.kind), from_eye, scene.sun_direction);
    };
    const float3 all = seen(own.color);
    const float3 mirrored = seen(float3(0.0));
    const float3 usual = own.is_dyed_hair ? float3(PersonDye::brightness(surface.usual)) : picture;
    const float3 share = own.detail * (all - mirrored) / max(usual, 1e-4);
    out.light = half3(own.is_dyed_hair ? share : min(share, 6.0));
    out.added = half3(all - float3(out.light) * usual);
    out.is_grey = own.is_dyed_hair;
    out.presence = half(person.presence);
    out.surface = in.surface;
    out.layer = 0;
    out.viewport = 0;
    return out;
}

static half4 color_of(AfarFragment in, constant VWPersonSurface& surface, PersonTextures textures, bool is_front) {
    half4 picture = 1.0;
    if (surface.color.shelf != VWPeopleNoPicture) {
        picture = half4(textures.shelves[surface.color.shelf].sample(kPicture, in.uv, surface.color.layer));
    }
    if (in.is_grey) {
        // As PersonDye::hair().
        const float usual = PersonDye::brightness(surface.usual);
        picture.rgb = half(clamp(PersonDye::brightness(float3(picture.rgb)), 0.2 * usual, 2.0 * usual));
    }
    const bool is_inside = !is_front && surface.kind == VWPersonCloth;
    return half4((picture.rgb * in.light + in.added) * (is_inside ? half(kInsideOfCloth) : 1.0h), picture.a);
}

[[early_fragment_tests]]
fragment half4 person_afar_fragment(AfarFragment in [[stage_in]], bool is_front [[front_facing]],
                                    PersonTextures textures,
                                    constant VWPersonSurface* surfaces [[buffer(VWPeopleBufferSurfaces)]]) {
    return half4(color_of(in, surfaces[in.surface], textures, is_front).rgb, 1.0h);
}

/// As person_cut_fragment.
fragment half4 person_afar_cut_fragment(AfarFragment in [[stage_in]], bool is_front [[front_facing]],
                                        PersonTextures textures,
                                        constant VWPersonSurface* surfaces [[buffer(VWPeopleBufferSurfaces)]]) {
    constant auto& surface = surfaces[in.surface];
    const half4 color = color_of(in, surface, textures, is_front);
    if (is_hole(float(color.a), surface.color, textures, in.uv) || is_left_out(in.position.xy, in.presence)) {
        discard_fragment();
    }
    return half4(color.rgb, 1.0h);
}

fragment half4 person_afar_soft_fragment(AfarFragment in [[stage_in]], bool is_front [[front_facing]],
                                         PersonTextures textures,
                                         constant VWPersonSurface* surfaces [[buffer(VWPeopleBufferSurfaces)]]) {
    const half4 color = color_of(in, surfaces[in.surface], textures, is_front);
    return half4(color.rgb, color.a * (in.presence < 0.0h ? 1.0h + in.presence : in.presence));
}
