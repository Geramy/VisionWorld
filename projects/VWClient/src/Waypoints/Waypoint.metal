#include <metal_stdlib>

using namespace metal;

#include <VWClient/Hud/Glass.h>
#include <VWClient/Waypoints/WaypointShaderTypes.h>

struct WaypointFragment {
    float4 position [[position]];
    /// From -1 to 1, upwards.
    float2 corner;
    float2 half_size [[flat]];
    float rim [[flat]];
    float opacity [[flat]];
    int is_dashed [[flat]];
    uint layer [[render_target_array_index]];
    uint viewport [[viewport_array_index]];
};

vertex WaypointFragment waypoint_vertex(uint id [[vertex_id]], uint instance [[instance_id]],
                                        ushort view [[amplification_id]],
                                        constant VWWaypoint* waypoints [[buffer(VWBufferIndexSign)]],
                                        constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    constant auto& waypoint = waypoints[instance];
    const float2 corner = float2(id & 1, id >> 1) * 2.0 - 1.0;
    const float3 at = waypoint.centre + waypoint.right * corner.x + waypoint.up * corner.y;
    return {scene.views[view].projection_from_world * float4(at, 1.0), corner, waypoint.half_size,
            waypoint.rim, waypoint.opacity, waypoint.is_dashed, 0, 0};
}

/// Glass with what is painted on it, in one layer.
fragment float4 waypoint_sign_fragment(WaypointFragment in [[stage_in]],
                                       texture2d<float> picture [[texture(VWTextureIndexPicture)]]) {
    constexpr sampler smooth(filter::linear, mip_filter::linear, max_anisotropy(4));
    const float2 from_corner = abs(in.corner * in.half_size) - (in.half_size - 1.0);
    const float inside =
        1.0 - length(max(from_corner, 0.0)) - min(max(from_corner.x, from_corner.y), 0.0);
    const float4 ground = glass::with_rim(glass::kGround, inside, in.rim, in.corner.y);

    // Already multiplied by its alpha.
    const float4 painted = picture.sample(smooth, float2(0.5 + 0.5 * in.corner.x, 0.5 - 0.5 * in.corner.y), bias(-0.5));
    const float seen = ground.a * (1.0 - painted.a);
    const float alpha = painted.a + seen;
    if (alpha < 0.01) {
        discard_fragment();
    }
    return float4((painted.rgb + ground.rgb * seen) / alpha, alpha * in.opacity);
}

/// From the sign down to the place, where it ends in a dot that lies on the ground.
fragment float4 waypoint_line_fragment(WaypointFragment in [[stage_in]]) {
    constexpr float2 kDot = float2(3.0, 1.4);
    const float2 place = in.corner * in.half_size;
    const float from_foot = place.y + in.half_size.y;
    const float pixel = fwidth(place.x);
    const float gap = in.is_dashed != 0 ? step(0.55, fract(from_foot / 12.0)) : 0.0;
    const float line = (1.0 - smoothstep(1.0 - pixel, 1.0 + pixel, abs(place.x))) * (1.0 - gap);
    const float from_dot = length(float2(place.x, from_foot - kDot.y) / kDot);
    const float dot = 1.0 - smoothstep(1.0 - pixel / kDot.y, 1.0, from_dot);
    const float alpha = max(line * 0.85, dot) * in.opacity;
    if (alpha < 0.01) {
        discard_fragment();
    }
    return float4(float3(0.95), alpha);
}
