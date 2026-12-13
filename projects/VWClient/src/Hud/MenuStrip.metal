#include <metal_stdlib>

using namespace metal;

#include <VWClient/Hud/FlatSpace.h>
#include <VWClient/Hud/Glass.h>
#include <VWClient/Render/ShaderTypes.h>

struct MenuStripFragment {
    float4 position [[position]];
    /// From the middle, in halves of its height.
    float2 place;
    float half_length [[flat]];
    float opacity [[flat]];
    uint layer [[render_target_array_index]];
    uint viewport [[viewport_array_index]];
};

vertex MenuStripFragment menu_strip_vertex(uint id [[vertex_id]], ushort view [[amplification_id]],
                                           constant VWMenuStrip& strip [[buffer(VWBufferIndexMenuStrip)]],
                                           constant VWFlatSpace& space [[buffer(VWBufferIndexFlatSpace)]]) {
    /// As many as MenuStripPass draws.
    constexpr float kSteps = 24.0;
    const float half_angle = acos(clamp(dot(strip.left, strip.right), -1.0, 1.0)) / 2.0;
    const float3 ahead = normalize(strip.left + strip.right);
    const float3 aside = normalize(strip.right - strip.left);
    const float end = half_angle + strip.half_height;
    const float along = mix(-end, end, float(id >> 1) / kSteps);
    const float upwards = (float(id & 1) * 2.0 - 1.0) * strip.half_height;
    const float3 way = (ahead * cos(along) + aside * sin(along)) * cos(upwards) + strip.up * sin(upwards);
    return {on_screen(way * strip.metres, view, space), float2(along, upwards) / strip.half_height,
            half_angle / strip.half_height, strip.opacity, 0, 0};
}

fragment float4 menu_strip_fragment(MenuStripFragment in [[stage_in]]) {
    const float beyond = max(abs(in.place.x) - in.half_length, 0.0);
    const float from_middle = length(float2(beyond, in.place.y));
    const float4 color = glass::with_rim(glass::kGround, 1.0 - from_middle, 0.02, in.place.y);
    if (color.a * in.opacity < 0.01) {
        discard_fragment();
    }
    return float4(color.rgb, color.a * in.opacity);
}
