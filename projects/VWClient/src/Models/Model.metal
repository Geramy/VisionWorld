#include <VWClient/Models/ModelShaderTypes.h>
#include <VWClient/Render/ShaderTypes.h>

#include "ModelLight.h"

using namespace metal;

struct ModelFragment {
    float4 position [[position]];
    float3 world;
    float3 normal;
    float2 picture;
    float3 dye;
    float sunlight;
    uint view [[flat]];
    uint layer [[render_target_array_index]];
    uint viewport [[viewport_array_index]];
};

static float3 taken(const device float (&v)[3]) {
    return float3(v[0], v[1], v[2]);
}

vertex ModelFragment model_vertex(uint id [[vertex_id]], ushort view [[amplification_id]],
                                  const device VWModelPoint* points [[buffer(VWBufferIndexVertices)]],
                                  constant float4x4& world_from_file [[buffer(VWBufferIndexModel)]],
                                  constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    const device auto& in = points[id];
    const float3 world = (world_from_file * float4(taken(in.place), 1.0)).xyz;
    return {scene.views[view].projection_from_world * float4(world, 1.0),
            world,
            normalize((world_from_file * float4(taken(in.normal), 0.0)).xyz),
            float2(in.picture[0], in.picture[1]),
            unpack_unorm4x8_to_float(in.dye).rgb,
            sunlight_at(world, scene.sun_direction, scene.clouds),
            view,
            0,
            0};
}

fragment float4 model_fragment(ModelFragment in [[stage_in]], bool is_front [[front_facing]],
                               constant VWModelMaterial& look [[buffer(VWBufferIndexModel)]],
                               texture2d<float> colors [[texture(VWTextureIndexPicture)]],
                               texture2d<float> slopes [[texture(VWTextureIndexSlopes)]],
                               constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    constexpr sampler picture(filter::linear, mip_filter::linear, address::repeat, max_anisotropy(4));
    float4 own = look.color * float4(in.dye, 1.0);
    if (look.has_color_picture) {
        const float4 found = colors.sample(picture, in.picture);
        // The system stores colours faded by how solid they are.
        own *= float4(found.rgb / max(found.a, 0.004), found.a);
    }
    if (own.a < look.cut_below) {
        discard_fragment();
    }
    float3 normal = normalize(in.normal);
    if (look.has_slope_picture) {
        normal = with_slopes(normal, in.world, in.picture,
                             slopes.sample(picture, in.picture).xyz * 2.0 - 1.0);
    }
    const ModelSurface surface{own.rgb, look.glow, look.roughness, look.metal, 1.0};
    return float4(lit(surface, is_front ? normal : -normal, in.world, in.sunlight,
                      scene.views[in.view].eye_position, scene.sun_direction),
                  own.a);
}
