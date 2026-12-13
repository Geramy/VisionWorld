#include <metal_stdlib>

using namespace metal;

#include <VWClient/Hud/FlatSpace.h>
#include <VWClient/Hud/Glass.h>
#include <VWClient/Render/ShaderTypes.h>

struct RoundButtonFragment {
    float4 position [[position]];
    /// From the centre; 1 is the rim.
    float2 place;
    float2 on_picture;
    float4 disc [[flat]];
    float level [[flat]];
    float pressed [[flat]];
    uint picture [[flat]];
    float opacity [[flat]];
    float lit [[flat]];
    uint layer [[render_target_array_index]];
    uint viewport [[viewport_array_index]];
};

vertex RoundButtonFragment round_button_vertex(
    uint id [[vertex_id]], uint instance [[instance_id]], ushort view [[amplification_id]],
    constant VWRoundButton* buttons [[buffer(VWBufferIndexRoundButton)]],
    constant float& half_side [[buffer(VWBufferIndexButtonSide)]],
    constant VWFlatSpace& space [[buffer(VWBufferIndexFlatSpace)]]) {
    constant auto& button = buttons[instance];
    const float2 corner = float2(id & 1, id >> 1) * 2.0 - 1.0;
    const float2 place = corner * half_side;
    const float size = mix(1.0, 0.88, button.pressed);
    const float3 at = button.centre + (button.right * place.x + button.up * place.y) * size;
    return {on_screen(at, view, space), place, float2(0.5 + 0.5 * corner.x, 0.5 - 0.5 * corner.y),
            button.disc, button.level, button.pressed, button.picture, button.opacity, button.lit, 0, 0};
}

fragment float4 round_button_fragment(RoundButtonFragment in [[stage_in]],
                                      texture2d_array<float> pictures [[texture(VWTextureIndexPicture)]]) {
    constexpr sampler smooth(filter::linear, mip_filter::linear, max_anisotropy(4));
    const float from_centre = length(in.place);
    const float pixel = fwidth(from_centre);
    float4 disc = in.disc.a > 0.0 ? in.disc : mix(glass::kButton, glass::kLit, in.lit);
    if (in.level > 0.0) {
        disc.rgb *= mix(1.0, 2.5, 1.0 - smoothstep(-pixel, pixel, in.place.y - (2.0 * in.level - 1.0)));
    }
    disc = glass::with_rim(mix(disc, glass::kPressed, in.pressed), 1.0 - from_centre, 0.04, in.place.y);

    // The symbol and the number are already multiplied by their alpha. Names are beyond the rim
    // and stay light.
    float4 picture = pictures.sample(smooth, in.on_picture, in.picture, bias(-0.5));
    picture.rgb *= from_centre < 1.0 ? mix(1.0, glass::kSymbolOnLit, in.lit) : 1.0;
    // A short line says it too, for those who do not tell it from the light.
    constexpr float2 kLineEnd = float2(0.22, -0.74);
    constexpr float kHalfLine = 0.05;
    const float off_line = length(float2(max(abs(in.place.x) - kLineEnd.x, 0.0), in.place.y - kLineEnd.y));
    const float line = in.lit * (1.0 - smoothstep(kHalfLine - 0.02, kHalfLine + 0.02, off_line));
    picture = mix(picture, float4(float3(glass::kSymbolOnLit), 1.0), line);

    const float seen = disc.a * (1.0 - picture.a);
    const float alpha = picture.a + seen;
    // Nothing there must not hide what is behind.
    if (alpha < 0.01) {
        discard_fragment();
    }
    return float4((picture.rgb + disc.rgb * seen) / alpha, alpha * in.opacity);
}
