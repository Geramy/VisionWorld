#include "Clouds.h"
#include "PersonLight.h"
#include "PersonPoint.h"
#include "PersonPose.h"

using namespace metal;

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
    const PosedPoint posed{in, body, bones + person.first_bone,
                           moved_by_shapes(id - body.first_point, body, starts, moves, shapes + person.first_shape)};
    const float3 tint = float3(in.tint[0], in.tint[1], in.tint[2]) / 255.0;

    PersonFragment out;
    out.position = scene.views[view].projection_from_world * float4(posed.world, 1.0);
    out.world = posed.world;
    out.normal = half3(posed.normal);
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
    return through_air(light.on(color, surface.kind), in.from_eye, scene.sun_direction);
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

/// For hair, which is cut out of its picture, and for people who are too close.
fragment float4 person_cut_fragment(PersonFragment point [[stage_in]], bool is_front [[front_facing]],
                                    ushort view [[amplification_id]], PersonTextures textures,
                                    constant VWPersonSurface* surfaces [[buffer(VWPeopleBufferSurfaces)]],
                                    constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    constant auto& surface = surfaces[point.surface];
    const PersonSpot in{point, scene.views[view]};
    const float4 color = color_of(in, surface, textures);
    if (is_hole(color.a, surface.color, textures, in.uv) || is_left_out(in.pixel, in.presence)) {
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
