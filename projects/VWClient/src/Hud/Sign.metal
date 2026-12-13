#include <metal_stdlib>

using namespace metal;

#include <VWClient/Hud/FlatSpace.h>
#include <VWClient/Render/ShaderTypes.h>

struct SignFragment {
    float4 position [[position]];
    float2 place;
    float opacity [[flat]];
    uint layer [[render_target_array_index]];
    uint viewport [[viewport_array_index]];
};

vertex SignFragment sign_vertex(uint id [[vertex_id]], ushort view [[amplification_id]],
                                constant VWSign& sign [[buffer(VWBufferIndexSign)]],
                                constant VWFlatSpace& space [[buffer(VWBufferIndexFlatSpace)]]) {
    const float2 corner = float2(id & 1, id >> 1) * 2.0 - 1.0;
    const float3 at = sign.centre + sign.right * corner.x + sign.up * corner.y;
    return {on_screen(at, view, space),
            float2(0.5 + 0.5 * corner.x, 0.5 - 0.5 * corner.y), sign.opacity, 0, 0};
}

fragment float4 sign_fragment(SignFragment in [[stage_in]],
                              texture2d<float> picture [[texture(VWTextureIndexPicture)]]) {
    constexpr sampler smooth(filter::linear, mip_filter::linear, max_anisotropy(4));
    const float4 color = picture.sample(smooth, in.place, bias(-0.5));
    // Nothing there must not hide what is behind.
    if (color.a < 0.01) {
        discard_fragment();
    }
    return float4(color.rgb / color.a, color.a * in.opacity);
}
