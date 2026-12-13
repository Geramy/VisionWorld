#include <VWClient/Render/SkinShaderTypes.h>

#include "PeoplePictures.h"
#include "PersonDye.h"

using namespace metal;

struct SkinPoint {
    float4 position [[position]];
    float2 uv;
    /// As in VWPersonPoint: x on lips, and z where blood shows through.
    float3 marks;
};

static float4 on_canvas(float2 place) {
    return float4(place.x * 2.0 - 1.0, 1.0 - place.y * 2.0, 0.0, 1.0);
}

static float2 corner_of(uint id) {
    return float2(id & 1, id >> 1);
}

vertex SkinPoint skin_step_vertex(uint id [[vertex_id]], uint number [[instance_id]],
                                  constant VWSkinStep* steps [[buffer(VWSkinBufferSteps)]]) {
    constant auto& step = steps[number];
    const float2 corner = corner_of(id);
    return {on_canvas(mix(step.to.xy, step.to.zw, step.is_turned ? corner.yx : corner)),
            mix(step.from.xy, step.from.zw, corner), float3(0.0)};
}

vertex SkinPoint usual_skin_vertex(uint id [[vertex_id]]) {
    return {on_canvas(corner_of(id)), corner_of(id), float3(0.0)};
}

/// The triangles of a person, laid out as in the picture of one surface.
vertex SkinPoint marked_skin_vertex(uint id [[vertex_id]],
                                    constant VWUsualSkin& skin [[buffer(VWSkinBufferUsual)]],
                                    const device VWPersonPoint* points [[buffer(VWSkinBufferPoints)]]) {
    const device auto& point = points[id];
    if (point.surface != skin.surface) {
        return {float4(0.0, 0.0, 2.0, 1.0), float2(0.0), float3(0.0)};
    }
    const float2 uv = float2(point.uv[0], point.uv[1]) / 65535.0;
    return {on_canvas(uv), uv, 1.0 - float3(point.tint[0], point.tint[1], point.tint[2]) / 255.0};
}

fragment float4 usual_skin_fragment(SkinPoint in [[stage_in]], PersonTextures textures,
                                    constant VWUsualSkin& skin [[buffer(VWSkinBufferUsual)]]) {
    const float4 own = textures.shelves[skin.picture.shelf].sample(kPicture, in.uv, skin.picture.layer);
    if (skin.dye.w == 0.0) {
        return float4(own.rgb * skin.dye.rgb, 1.0);
    }
    const PersonDye dye = {skin.usual, skin.dye.rgb};
    const float3 around = blurred(textures, skin.picture, in.uv).rgb;
    return float4(dye.skin(own.rgb, around, skin.growth, in.marks.x, in.marks.z), 1.0);
}

fragment float4 skin_picture_fragment(SkinPoint in [[stage_in]],
                                      texture2d<float> picture [[texture(VWSkinTexturePicture)]]) {
    return picture.sample(kPicture, in.uv);
}

fragment float4 plain_picture_fragment(SkinPoint in [[stage_in]],
                                       texture2d<float> picture [[texture(VWSkinTexturePicture)]]) {
    const float4 color = picture.read(uint2(in.position.xy));
    return float4(color.rgb * color.a, color.a);
}

fragment float4 left_out_fragment(SkinPoint in [[stage_in]],
                                  texture2d<float> picture [[texture(VWSkinTexturePicture)]]) {
    return float4(0.0, 0.0, 0.0, picture.sample(kPicture, in.uv).r);
}
