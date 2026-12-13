#include <metal_stdlib>

using namespace metal;

#include <VWClient/Hud/FlatSpace.h>
#include <VWClient/Render/ShaderTypes.h>

struct OptionsFragment {
    float4 position [[position]];
    float2 place;
    uint layer [[render_target_array_index]];
    uint viewport [[viewport_array_index]];
};

vertex OptionsFragment options_vertex(uint id [[vertex_id]], ushort view [[amplification_id]],
                                      constant VWOptions& options [[buffer(VWBufferIndexOptions)]],
                                      constant VWFlatSpace& space
                                      [[buffer(VWBufferIndexFlatSpace)]]) {
    const float2 corner = float2(id & 1, id >> 1) * 2.0 - 1.0;
    const float3 at = options.centre + options.right * corner.x + options.up * corner.y;
    return {on_screen(at, view, space),
            float2(0.5 + 0.5 * corner.x, 0.5 - 0.5 * corner.y), 0, 0};
}

fragment float4 options_fragment(OptionsFragment in [[stage_in]],
                                 constant VWOptions& options [[buffer(VWBufferIndexOptions)]],
                                 texture2d<float> picture [[texture(VWTextureIndexPicture)]]) {
    constexpr sampler smooth(filter::linear, mip_filter::linear, max_anisotropy(4));
    const float4 color = picture.sample(smooth, in.place, bias(-0.5));
    // Nothing there must not hide what is behind.
    if (color.a < 0.01) {
        discard_fragment();
    }
    const bool is_pressed = in.place.y >= options.pressed.x && in.place.y <= options.pressed.y;
    return float4(color.rgb / color.a + (is_pressed ? 0.15 : 0.0), color.a);
}
