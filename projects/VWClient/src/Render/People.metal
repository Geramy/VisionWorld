#include <VWClient/Render/PeopleShaderTypes.h>
#include <VWClient/Render/ShaderTypes.h>

#include "Clouds.h"
#include "PeoplePictures.h"
#include "PersonDye.h"
#include "PersonLight.h"

using namespace metal;

struct PersonFragment {
    float4 position [[position]];
    float3 world;
    float3 normal;
    float2 uv;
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

/// The other way round of folded() in tools/avatar/packing/person_file.py.
static float3 unfolded(float2 flat) {
    float3 normal = float3(flat, 1.0 - abs(flat.x) - abs(flat.y));
    const float below = saturate(-normal.z);
    normal.xy += select(float2(below), float2(-below), normal.xy >= 0.0);
    return normalize(normal);
}

static float3 moved_by_shapes(uint point, constant VWPersonBody& body, const device uint* starts,
                              const device VWPersonMove* moves, const device float* shares) {
    float3 sum = 0.0;
    for (uint i = starts[body.first_start + point]; i < starts[body.first_start + point + 1]; ++i) {
        const device auto& move = moves[i];
        sum += float3(move.offset[0], move.offset[1], move.offset[2]) * shares[move.shape];
    }
    return sum * (body.move_size / 32767.0);
}

/// For each person, before the picture; see PeopleSunlight.
kernel void people_sunlight(uint number [[thread_position_in_grid]],
                            const device VWPerson* people [[buffer(VWPeopleBufferPeople)]],
                            device float* sunlight [[buffer(VWPeopleBufferSunlight)]],
                            constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    sunlight[number] = sunlight_at(people[number].place, scene.sun_direction, scene.clouds);
}

vertex PersonFragment person_vertex(uint id [[vertex_id]], uint instance [[instance_id]],
                                    ushort view [[amplification_id]],
                                    const device VWPersonPoint* points [[buffer(VWPeopleBufferPoints)]],
                                    const device VWPerson* people [[buffer(VWPeopleBufferPeople)]],
                                    const device VWPersonBone* bones [[buffer(VWPeopleBufferBones)]],
                                    const device uint* starts [[buffer(VWPeopleBufferStarts)]],
                                    const device VWPersonMove* moves [[buffer(VWPeopleBufferMoves)]],
                                    const device float* shapes [[buffer(VWPeopleBufferShapes)]],
                                    constant VWPersonBody& body [[buffer(VWPeopleBufferBody)]],
                                    constant VWPersonSurface* surfaces [[buffer(VWPeopleBufferSurfaces)]],
                                    const device float* sunlight [[buffer(VWPeopleBufferSunlight)]],
                                    constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    const device auto& in = points[id];
    const device auto& person = people[instance];
    float3 rest = body.low + body.size * float3(in.place[0], in.place[1], in.place[2]) / 65535.0;
    const uint point = id - body.first_point;
    if (point < body.moved_count) {
        rest += moved_by_shapes(point, body, starts, moves, shapes + person.first_shape);
    }
    const device VWPersonBone* own = bones + person.first_bone;
    float4 rows[3] = {0.0, 0.0, 0.0};
    for (int i = 0; i < 4; ++i) {
        const float weight = float(in.weights[i]) / 255.0;
        for (int row = 0; row < 3; ++row) {
            rows[row] += weight * own[in.bones[i]].rows[row];
        }
    }
    const float4 at = float4(rest, 1.0);
    const float3 world = float3(dot(rows[0], at), dot(rows[1], at), dot(rows[2], at));
    const float3 normal = unfolded(float2(in.normal[0], in.normal[1]) / 32767.0);
    const float3 tint = float3(in.tint[0], in.tint[1], in.tint[2]) / 255.0;

    PersonFragment out;
    out.position = scene.views[view].projection_from_world * float4(world, 1.0);
    out.world = world;
    out.normal = float3(dot(rows[0].xyz, normal), dot(rows[1].xyz, normal), dot(rows[2].xyz, normal));
    out.uv = float2(in.uv[0], in.uv[1]) / 65535.0;
    out.dye = person.dyes[surfaces[in.surface].part];
    out.growth = person.growth;
    out.tint = tint * tint * (out.dye.w > 0.0 ? float3(1.0) : out.dye.rgb);
    out.shade = float(in.shade) / 255.0;
    out.surface = in.surface;
    out.presence = person.presence;
    out.sunlight = sunlight[instance];
    out.view = view;
    out.layer = 0;
    out.viewport = 0;
    return out;
}

/// Tilts a normal by the slopes of a picture. The skin of the picture is found from how
/// it changes from pixel to pixel, which saves a tangent at each point.
static float3 with_folds(float3 normal, float3 world, float2 uv, float2 slope) {
    const float3 across = cross(dfdy(world), normal);
    const float3 down = cross(normal, dfdx(world));
    const float3 along_u = across * dfdx(uv.x) + down * dfdy(uv.x);
    const float3 along_v = across * dfdx(uv.y) + down * dfdy(uv.y);
    const float size = max(dot(along_u, along_u), dot(along_v, along_v));
    if (size <= 0.0) {
        return normal;
    }
    const float upright = sqrt(saturate(1.0 - dot(slope, slope)));
    return normalize((along_u * slope.x - along_v * slope.y) / sqrt(size) + normal * upright);
}

static float4 color_of(PersonFragment in, constant VWPersonSurface& surface, PersonTextures textures) {
    float4 color = float4(in.tint, 1.0);
    if (surface.color.shelf != VWPeopleNoPicture) {
        color *= textures.shelves[surface.color.shelf].sample(kPicture, in.uv, surface.color.layer);
    }
    if (in.dye.w > 0.0) {
        const PersonDye dye = {surface.usual, in.dye.rgb};
        color.rgb = surface.kind == VWPersonSkin
                        ? dye.skin(color.rgb, in.tint * blurred(textures, surface.color, in.uv).rgb, in.growth)
                    : surface.kind == VWPersonWet ? dye.eyes(color.rgb, in.uv)
                                                  : dye.hair(color.rgb);
    }
    return color;
}

static float3 lit(PersonFragment in, float3 color, constant VWPersonSurface& surface, bool is_front,
                  PersonTextures textures, constant VWSceneUniforms& scene) {
    const float3 from_eye = in.world - scene.views[in.view].eye_position;
    float3 normal = normalize(in.normal);
    // The inside of cloth, but not a triangle that a fold has turned over.
    if (!is_front && dot(normal, from_eye) > 0.0) {
        normal = -normal;
    }
    if (surface.slope.shelf != VWPeopleNoPicture) {
        const float4 picture = textures.shelves[surface.slope.shelf].sample(kPicture, in.uv, surface.slope.layer);
        const float2 slope = picture.ra * 2.0 - 1.0;
        normal = with_folds(normal, in.world, in.uv, slope);
    }
    const PersonLight light = {normal, -normalize(from_eye), scene.sun_direction, in.sunlight, in.shade,
                               surface.roughness};
    return through_air(light.on(color, surface.kind), from_eye, scene.sun_direction);
}

/// For triangles without holes, so the chip can skip what is behind them.
[[early_fragment_tests]]
fragment float4 person_fragment(PersonFragment in [[stage_in]], bool is_front [[front_facing]],
                                PersonTextures textures,
                                constant VWPersonSurface* surfaces [[buffer(VWPeopleBufferSurfaces)]],
                                constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    constant auto& surface = surfaces[in.surface];
    return float4(lit(in, color_of(in, surface, textures).rgb, surface, is_front, textures, scene), 1.0);
}

/// Leaves out a growing share of the pixels, spread evenly.
static bool is_left_out(float2 pixel, float presence) {
    const float spread = fract(52.9829189 * fract(dot(pixel, float2(0.06711056, 0.00583715))));
    return presence <= spread;
}

/// For hair, which is cut out of its picture, and for people who are too close.
fragment float4 person_cut_fragment(PersonFragment in [[stage_in]], bool is_front [[front_facing]],
                                    PersonTextures textures,
                                    constant VWPersonSurface* surfaces [[buffer(VWPeopleBufferSurfaces)]],
                                    constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    constant auto& surface = surfaces[in.surface];
    float4 color = color_of(in, surface, textures);
    if (surface.color.shelf != VWPeopleNoPicture) {
        // Smaller pictures blur thin strands away, so further off less is enough.
        const float blur = textures.shelves[surface.color.shelf].calculate_clamped_lod(kPicture, in.uv);
        color.a *= 1.0 + 0.25 * blur;
    }
    if (color.a < 0.45 || is_left_out(in.position.xy, in.presence)) {
        discard_fragment();
    }
    return float4(lit(in, color.rgb, surface, is_front, textures, scene), 1.0);
}

/// For brows and lashes, which lie on skin that is already there.
fragment float4 person_soft_fragment(PersonFragment in [[stage_in]], bool is_front [[front_facing]],
                                     PersonTextures textures,
                                     constant VWPersonSurface* surfaces [[buffer(VWPeopleBufferSurfaces)]],
                                     constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    constant auto& surface = surfaces[in.surface];
    const float4 color = color_of(in, surface, textures);
    return float4(lit(in, color.rgb, surface, is_front, textures, scene), color.a * in.presence);
}
