#include <VWClient/Render/ShaderTypes.h>

#include <metal_stdlib>

using namespace metal;

struct NameFragment {
    float4 position [[position]];
    /// From -1 to 1 across the plate, and the same in half heights of it.
    float2 corner;
    float half_width [[flat]];
    float opacity [[flat]];
    float used_width [[flat]];
    uint picture [[flat]];
    uint layer [[render_target_array_index]];
    uint viewport [[viewport_array_index]];
};

vertex NameFragment name_vertex(uint id [[vertex_id]], uint instance [[instance_id]],
                                ushort view [[amplification_id]],
                                constant VWNameTag* tags [[buffer(VWBufferIndexNames)]],
                                constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    constant auto& tag = tags[instance];
    const float2 corner = float2(id & 1, id >> 1) * 2.0 - 1.0;
    const float3 world = tag.centre + tag.right * corner.x + tag.up * corner.y;
    return {scene.views[view].projection_from_world * float4(world, 1.0), corner,
            length(tag.right) / length(tag.up), tag.opacity, tag.used_width, tag.picture, 0, 0};
}

/// White letters on a dark plate with round ends, readable over snow and sky.
fragment float4 name_fragment(NameFragment in [[stage_in]],
                              texture2d_array<float> pictures [[texture(VWTextureIndexPicture)]]) {
    const float2 place = float2(in.corner.x * in.half_width, in.corner.y);
    const float from_middle = length(float2(max(abs(place.x) - (in.half_width - 1.0), 0.0), place.y));
    const float pixel = fwidth(place.y);
    const float plate = smoothstep(1.0, 1.0 - 1.5 * pixel, from_middle);

    constexpr sampler smooth(filter::linear, mip_filter::linear, max_anisotropy(4));
    const float2 uv = float2(0.5 + 0.5 * in.corner.x * in.used_width, 0.5 - 0.5 * in.corner.y);
    const float letters = pictures.sample(smooth, uv, in.picture).r;

    const float alpha = plate * in.opacity * mix(0.5, 1.0, letters);
    // Nothing there must not hide what is behind.
    if (alpha < 0.01) {
        discard_fragment();
    }
    return float4(float3(mix(0.012, 0.95, letters)), alpha);
}
