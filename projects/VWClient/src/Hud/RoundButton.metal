#include <VWClient/Render/ShaderTypes.h>

#include <metal_stdlib>

using namespace metal;

struct RoundButtonFragment {
    float4 position [[position]];
    /// From the centre; 1 is the rim.
    float2 place;
    uint layer [[render_target_array_index]];
    uint viewport [[viewport_array_index]];
};

vertex RoundButtonFragment round_button_vertex(uint id [[vertex_id]],
                                               ushort view [[amplification_id]],
                                               constant VWRoundButton& button
                                               [[buffer(VWBufferIndexRoundButton)]],
                                               constant VWSceneUniforms& scene
                                               [[buffer(VWBufferIndexScene)]]) {
    // A little larger than the rim, for its soft edge.
    const float2 place = (float2(id & 1, id >> 1) * 2.0 - 1.0) * 1.1;
    const float size = mix(1.0, 0.88, button.pressed);
    const float3 world = button.centre + (button.right * place.x + button.up * place.y) * size;
    return {scene.views[view].projection_from_world * float4(world, 1.0), place, 0, 0};
}

/// Three lines, negative inside.
static float distance_to_menu(float2 place) {
    constexpr float kHalfLength = 0.40;
    constexpr float kApart = 0.27;
    constexpr float kHalfLine = 0.065;
    const float nearest = clamp(round(place.y / kApart), -1.0, 1.0) * kApart;
    const float2 offset = float2(max(abs(place.x) - kHalfLength, 0.0), place.y - nearest);
    return length(offset) - kHalfLine;
}

fragment float4 round_button_fragment(RoundButtonFragment in [[stage_in]],
                                      constant VWRoundButton& button
                                      [[buffer(VWBufferIndexRoundButton)]]) {
    constexpr float3 kDark = float3(0.012, 0.015, 0.02);
    constexpr float3 kPressed = float3(0.16, 0.18, 0.20);
    const float from_centre = length(in.place);
    const float pixel = fwidth(from_centre);
    const float symbol = distance_to_menu(in.place);
    const float drawn = 1.0 - smoothstep(-0.7 * pixel, 0.7 * pixel, symbol);
    const float rim = smoothstep(0.91 - pixel, 0.91 + pixel, from_centre);
    const float3 disc = mix(mix(kDark, kPressed, button.pressed), float3(0.80), rim);
    const float alpha = 1.0 - smoothstep(1.0 - pixel, 1.0 + pixel, from_centre);
    // Nothing there must not hide what is behind.
    if (alpha < 0.01) {
        discard_fragment();
    }
    return float4(mix(disc, float3(0.95), drawn), alpha);
}
