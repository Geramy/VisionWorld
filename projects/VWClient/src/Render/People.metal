#include "Clouds.h"
#include "PersonLight.h"
#include "PersonPoint.h"

using namespace metal;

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
                            device VWPerson* people [[buffer(VWPeopleBufferPeople)]],
                            constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    people[number].sunlight = sunlight_at(people[number].place, scene.sun_direction, scene.clouds);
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
    out.normal = half3(normalize(float3(dot(rows[0].xyz, normal), dot(rows[1].xyz, normal), dot(rows[2].xyz, normal))));
    out.uv = float2(in.uv[0], in.uv[1]) / 65535.0;
    out.dye = half4(person.dyes[surfaces[in.surface].part]);
    out.growth = half3(person.growth);
    out.tint = half3(is_marked(surfaces[in.surface])
                         ? 1.0 - tint
                         : tint * tint * (out.dye.w > 0.0 ? float3(1.0) : float3(out.dye.rgb)));
    out.shade = half(float(in.shade) / 255.0);
    out.surface = in.surface;
    out.presence = half(person.presence);
    out.sunlight = half(person.sunlight);
    out.layer = 0;
    out.viewport = 0;
    return out;
}

static float3 lit(PersonSpot in, float3 color, constant VWPersonSurface& surface, bool is_front,
                  PersonTextures textures, constant VWSceneUniforms& scene) {
    float3 normal = in.normal;
    // The inside of cloth, but not a triangle that a fold has turned over.
    if (!is_front && dot(normal, in.from_eye) > 0.0) {
        normal = -normal;
        color *= surface.kind == VWPersonCloth ? kInsideOfCloth : 1.0;
    }
    if (surface.slope.shelf != VWPeopleNoPicture) {
        const float4 picture = textures.shelves[surface.slope.shelf].sample(kPicture, in.uv, surface.slope.layer);
        const float2 slope = picture.ra * 2.0 - 1.0;
        normal = PictureAxes{normal, in.world, in.uv}.tilted(slope);
    }
    const PersonLight light = {normal, -normalize(in.from_eye), scene.sun_direction, in.sunlight, in.shade,
                               surface.roughness};
    return through_air(light.on(color, surface.kind), in.from_eye, scene.sun_direction,
                       scene.metres_under_water);
}

/// For triangles without holes, so the chip can skip what is behind them.
[[early_fragment_tests]]
fragment float4 person_fragment(PersonFragment point [[stage_in]], bool is_front [[front_facing]],
                                ushort view [[amplification_id]], PersonTextures textures,
                                constant VWPersonSurface* surfaces [[buffer(VWPeopleBufferSurfaces)]],
                                constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    constant auto& surface = surfaces[point.surface];
    const PersonSpot in{point, scene.views[view]};
    return float4(lit(in, color_of(in, surface, textures).rgb, surface, is_front, textures, scene), 1.0);
}

/// Leaves out a growing share of the pixels, spread evenly.
static bool is_left_out(float2 pixel, float presence) {
    const float spread = fract(52.9829189 * fract(dot(pixel, float2(0.06711056, 0.00583715))));
    return presence <= spread;
}

/// For hair, which is cut out of its picture, and for people who are too close.
fragment float4 person_cut_fragment(PersonFragment point [[stage_in]], bool is_front [[front_facing]],
                                    ushort view [[amplification_id]], PersonTextures textures,
                                    constant VWPersonSurface* surfaces [[buffer(VWPeopleBufferSurfaces)]],
                                    constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    constant auto& surface = surfaces[point.surface];
    const PersonSpot in{point, scene.views[view]};
    float4 color = color_of(in, surface, textures);
    if (surface.color.shelf != VWPeopleNoPicture) {
        // Smaller pictures blur thin strands away, so further off less is enough.
        const float blur = textures.shelves[surface.color.shelf].calculate_clamped_lod(kPicture, in.uv);
        color.a *= 1.0 + 0.25 * blur;
    }
    if (color.a < 0.45 || is_left_out(in.pixel, in.presence)) {
        discard_fragment();
    }
    return float4(lit(in, color.rgb, surface, is_front, textures, scene), 1.0);
}

/// The thick of somebody's hair who is near. person_soft_fragment adds the thin ends to it.
fragment float4 person_thick_fragment(PersonFragment point [[stage_in]], bool is_front [[front_facing]],
                                      ushort view [[amplification_id]], PersonTextures textures,
                                      constant VWPersonSurface* surfaces [[buffer(VWPeopleBufferSurfaces)]],
                                      constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    constant auto& surface = surfaces[point.surface];
    const PersonSpot in{point, scene.views[view]};
    const float4 color = color_of(in, surface, textures);
    if (color.a < 0.9) {
        discard_fragment();
    }
    return float4(lit(in, color.rgb, surface, is_front, textures, scene), 1.0);
}

/// For brows, lashes and the ends of hair, which lie on what is already there.
fragment float4 person_soft_fragment(PersonFragment point [[stage_in]], bool is_front [[front_facing]],
                                     ushort view [[amplification_id]], PersonTextures textures,
                                     constant VWPersonSurface* surfaces [[buffer(VWPeopleBufferSurfaces)]],
                                     constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    constant auto& surface = surfaces[point.surface];
    const PersonSpot in{point, scene.views[view]};
    const float4 color = color_of(in, surface, textures);
    return float4(lit(in, color.rgb, surface, is_front, textures, scene), color.a * in.presence);
}
