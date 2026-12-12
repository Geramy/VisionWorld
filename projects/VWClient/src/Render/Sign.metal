#include <VWClient/Render/ShaderTypes.h>

#include <metal_stdlib>

using namespace metal;

struct SignFragment {
    float4 position [[position]];
    float2 place;
    float opacity [[flat]];
    uint layer [[render_target_array_index]];
    uint viewport [[viewport_array_index]];
};

vertex SignFragment sign_vertex(uint id [[vertex_id]], ushort view [[amplification_id]],
                                constant VWSign& sign [[buffer(VWBufferIndexSign)]],
                                constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    const float2 corner = float2(id & 1, id >> 1) * 2.0 - 1.0;
    const float3 world = sign.centre + sign.right * corner.x + sign.up * corner.y;
    float4 position = scene.views[view].projection_from_world * float4(world, 1.0);
    // The system corrects each frame for how the head really moved, and shifts near things
    // most. What is fixed in the view must stay, so it counts as far away.
    position.z = 0.0;
    return {position,
            float2(0.5 + 0.5 * corner.x, 0.5 - 0.5 * corner.y), sign.opacity, 0, 0};
}

fragment float4 sign_fragment(SignFragment in [[stage_in]],
                              texture2d<float> picture [[texture(VWTextureIndexSign)]]) {
    constexpr sampler smooth(filter::linear);
    const float4 color = picture.sample(smooth, in.place);
    // Nothing there must not hide what is behind.
    if (color.a < 0.01) {
        discard_fragment();
    }
    return float4(color.rgb / color.a, color.a * in.opacity);
}
