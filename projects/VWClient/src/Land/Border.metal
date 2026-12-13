#include <VWClient/Render/ShaderTypes.h>

#include <metal_stdlib>

using namespace metal;

struct BorderFragment {
    float4 position [[position]];
    /// 0 on the ground and 1 at the upper edge.
    float up;
    uint layer [[render_target_array_index]];
    uint viewport [[viewport_array_index]];
};

vertex BorderFragment border_vertex(uint id [[vertex_id]], uint instance [[instance_id]],
                                    ushort view [[amplification_id]],
                                    constant VWBorderStep* steps [[buffer(VWBufferIndexBorder)]],
                                    constant VWSceneUniforms& scene
                                    [[buffer(VWBufferIndexScene)]]) {
    // The ground between two steps may bulge a little.
    constexpr float kBelow = 0.19;
    constexpr float kPerMetreAway = 0.015;
    const float up = float(id >> 1);
    const float3 foot = (id & 1) != 0 ? steps[instance].to : steps[instance].from;
    const float4x4 projection = scene.views[view].projection_from_world;
    // So that a low one is still seen from far away.
    const float ahead = (projection * float4(foot, 1.0)).w;
    const float height = max(steps[instance].height, kPerMetreAway * ahead);
    const float3 world = foot + float3(0.0, mix(-kBelow, 1.0, up) * height, 0.0);
    return {projection * float4(world, 1.0), up, 0, 0};
}

fragment float4 border_fragment(BorderFragment in [[stage_in]]) {
    constexpr float3 kLight = float3(1.0, 0.72, 0.25);
    const float fade = 1.0 - in.up;
    return float4(kLight, 0.15 * fade + 0.7 * fade * fade * fade);
}
