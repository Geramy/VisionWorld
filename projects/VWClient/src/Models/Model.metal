#include <VWClient/Models/ModelShaderTypes.h>
#include <VWClient/Render/ShaderTypes.h>

#include "../Render/Clouds.h"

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

/// The direction of the surface with the small slopes of its picture.
static float3 with_slopes(float3 normal, float3 world, float2 place, float3 slope) {
    const float3 world_x = dfdx(world);
    const float3 world_y = dfdy(world);
    const float2 place_x = dfdx(place);
    const float2 place_y = dfdy(place);
    const float3 across = cross(world_y, normal);
    const float3 along = cross(normal, world_x);
    const float3 right = across * place_x.x + along * place_y.x;
    // Pictures have their first row at the top.
    const float3 up = -(across * place_x.y + along * place_y.y);
    const float longest = max(dot(right, right), dot(up, up));
    if (longest <= 0.0) {
        return normal;
    }
    return normalize((right * slope.x + up * slope.y) / sqrt(longest) + normal * slope.z);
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
    normal = is_front ? normal : -normal;

    const float3 sun = scene.sun_direction;
    const float3 from_eye = in.world - scene.views[in.view].eye_position;
    const float3 to_eye = -normalize(from_eye);
    const float3 from_ground = float3(0.10, 0.11, 0.05) * (0.5 - 0.5 * normal.y);
    const float edge = pow(1.0 - saturate(dot(normal, to_eye)), 5.0);
    const float straight = mix(0.04, 0.8, look.metal);
    const float mirrors = straight + (1.0 - straight) * edge * (1.0 - look.roughness);
    const float3 mirrored = reflect(-to_eye, normal);
    const float3 sky = mix(float3(0.10, 0.13, 0.05),
                           sky_color(float3(mirrored.x, abs(mirrored.y), mirrored.z), sun),
                           smoothstep(-look.roughness - 0.02, look.roughness + 0.02, mirrored.y));
    const float glint = pow(saturate(dot(normal, normalize(sun + to_eye))), mix(400.0, 8.0, look.roughness)) *
                        mix(2.0, 0.1, look.roughness) * in.sunlight;
    float3 color = own.rgb * (daylight(normal, sun, in.sunlight) + from_ground) * (1.0 - mirrors);
    // Metal dyes what it mirrors.
    color += (sky * mirrors + glint) * mix(float3(1.0), own.rgb, look.metal);
    return float4(through_air(color + look.glow, from_eye, sun), own.a);
}
