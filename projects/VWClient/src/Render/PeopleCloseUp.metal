#include "CloseUpLight.h"
#include "PersonPoint.h"

using namespace metal;

constexpr sampler kRepeating(filter::linear, mip_filter::linear, address::repeat, max_anisotropy(2));

/// The average of what skin_light() makes of the picture's third channel.
constant float kUsuallyOpen = 0.89;

/// How much of the finest detail to show, so that it comes softly when somebody walks up.
static float closeness(float metres) {
    return 1 - smoothstep(VW_CLOSE_UP_METRES * 0.6, VW_CLOSE_UP_METRES, metres);
}

/// What the marks of a place say about its relief. Light comes through cheeks a little and
/// through ears much more, and noses and foreheads are oily.
struct SkinZone {
    /// How deep the pores are, where 1 is usual.
    float pores;
    /// How deep the lines between them are.
    float lines;
    float lips;

    SkinZone(float3 marks)
        : pores((0.65 + 0.5 * marks.y + 1.2 * marks.z * (1.0 - marks.z)) * (1.0 - 0.9 * marks.x)),
          lines(1.05 + 0.15 * marks.y), lips(marks.x) {}

    /// Lips have lines down and no pores.
    float2 slope(float2 picture, float height) const {
        const float in_pore = 1.0 - metal::smoothstep(0.30, 0.65, height);
        return picture * metal::mix(lines, pores * 1.5, in_pore) * metal::mix(float2(1.0), float2(0.2, 1.0), lips);
    }
};

static float3 skin_light(PersonSpot in, float3 color, PictureAxes axes, float metres, PersonLight light,
                         constant VWPersonSurface& surface, texture2d<float> relief) {
    const float4 picture = relief.sample(kRepeating, in.uv * (surface.metres / VW_SKIN_RELIEF_METRES));
    const float close = closeness(metres);
    const float3 marks = is_marked(surface) ? in.tint : float3(0.0);
    const SkinZone zone{marks};
    const float2 slope = zone.slope(picture.rg * 2.0 - 1.0, picture.b) * close;
    const CloseUpSkin skin = {axes.tilted(slope * 0.62),
                              mix(1.0, saturate(picture.b * 1.25) / kUsuallyOpen, close * saturate(zone.pores)),
                              (picture.a - 0.5) * close, marks.x, marks.y, marks.z};
    return CloseUpLight{light}.skin(color, skin);
}

/// The eye under its clear, wet front: the colored ring lies deeper than the glass over it.
static float3 eye_light(PersonSpot in, PictureAxes axes, PersonLight light, constant VWPersonSurface& surface,
                        PersonTextures textures) {
    const float2 from_middle = EyePlace::from_middle(in.uv);
    const float out = length(from_middle) / EyePlace::kIris;
    const float over_iris = 1 - smoothstep(0.9, 1.12, out);
    const float2 sideways = float2(dot(light.to_eye, axes.along_u), dot(light.to_eye, axes.along_v));
    PersonSpot deeper = in;
    deeper.uv -= sideways * EyePlace::kIris * 0.22 * over_iris * saturate(1.2 - out * out);
    const float3 color = color_of(deeper, surface, textures).rgb;
    const float2 dome = from_middle / EyePlace::kIris * 0.42 * over_iris;
    // In the picture up is down.
    const float lid = smoothstep(-0.15, 0.75, -from_middle.y / EyePlace::kIris);
    return CloseUpLight{light}.eye(color, axes.tilted(float2(dome.x, -dome.y)), over_iris, lid);
}

/// For the few people who are nearest, where the rest of them is drawn by person_fragment.
[[early_fragment_tests]]
fragment float4 person_close_up_fragment(PersonFragment point [[stage_in]], bool is_front [[front_facing]],
                                         ushort view [[amplification_id]], PersonTextures textures,
                                         constant VWPersonSurface* surfaces [[buffer(VWPeopleBufferSurfaces)]],
                                         constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]],
                                         texture2d<float> relief [[texture(VWTextureIndexSkinRelief)]]) {
    constant auto& surface = surfaces[point.surface];
    const PersonSpot in{point, scene.views[view]};
    float3 normal = in.normal;
    const bool is_inside = !is_front && dot(normal, in.from_eye) > 0.0;
    if (is_inside) {
        normal = -normal;
    }
    const PictureAxes axes{normal, in.world, in.uv};
    if (surface.slope.shelf != VWPeopleNoPicture) {
        const float4 picture = textures.shelves[surface.slope.shelf].sample(kPicture, in.uv, surface.slope.layer);
        normal = axes.tilted(picture.ra * 2.0 - 1.0);
    }
    const PersonLight light = {normal, -normalize(in.from_eye), scene.sun_direction, in.sunlight, in.shade,
                               surface.roughness};
    if (surface.kind == VWPersonWet && surface.part == VWPeopleEyes) {
        return float4(eye_light(in, axes, light, surface, textures), 1.0);
    }
    const float3 color = color_of(in, surface, textures).rgb;
    if (surface.kind == VWPersonSkin) {
        return float4(skin_light(in, color, axes, length(in.from_eye), light, surface, relief), 1.0);
    }
    const bool is_dark = is_inside && surface.kind == VWPersonCloth;
    return float4(light.on(color * (is_dark ? kInsideOfCloth : 1.0), surface.kind), 1.0);
}
