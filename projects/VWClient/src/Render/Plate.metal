#include <VWClient/Render/ShaderTypes.h>

#include <metal_stdlib>

using namespace metal;

struct PlateFragment {
    float4 position [[position]];
    /// From -1 to 1 across the plate, and the same in half heights of it.
    float2 corner;
    float half_width [[flat]];
    float opacity [[flat]];
    float round [[flat]];
    float2 used [[flat]];
    uint picture [[flat]];
    float glow [[flat]];
    uint layer [[render_target_array_index]];
    uint viewport [[viewport_array_index]];
};

vertex PlateFragment plate_vertex(uint id [[vertex_id]], uint instance [[instance_id]],
                                ushort view [[amplification_id]],
                                constant VWPlate* plates [[buffer(VWBufferIndexPlates)]],
                                constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    constant auto& plate = plates[instance];
    const float2 corner = float2(id & 1, id >> 1) * 2.0 - 1.0;
    const float3 world = plate.centre + plate.right * corner.x + plate.up * corner.y;
    return {scene.views[view].projection_from_world * float4(world, 1.0), corner,
            length(plate.right) / length(plate.up), plate.opacity, plate.corner, plate.used, plate.picture,
            plate.glow, 0, 0};
}

/// White letters on a dark plate with round corners, readable over snow and sky.
fragment float4 plate_fragment(PlateFragment in [[stage_in]],
                              texture2d_array<float> pictures [[texture(VWTextureIndexPicture)]]) {
    const float2 place = float2(in.corner.x * in.half_width, in.corner.y);
    const float2 straight = float2(in.half_width, 1.0) - in.round;
    const float from_corner = length(max(abs(place) - straight, 0.0));
    const float pixel = fwidth(place.y);
    const float plate = smoothstep(in.round, in.round - 1.5 * pixel, from_corner);

    constexpr sampler smooth(filter::linear, mip_filter::linear, max_anisotropy(4));
    const float2 uv = 0.5 + 0.5 * float2(in.corner.x, -in.corner.y) * in.used;
    const float letters = pictures.sample(smooth, uv, in.picture).r;

    const float alpha = plate * in.opacity * mix(0.5, 1.0, letters);
    // Nothing there must not hide what is behind.
    if (alpha < 0.01) {
        discard_fragment();
    }
    const float inside = smoothstep(in.round - 0.14, in.round - 0.20, from_corner);
    const float rim = in.glow * (1.0 - inside);
    const float3 color = mix(float3(mix(0.012, 0.95, letters)), float3(0.10, 0.85, 0.30), rim);
    return float4(color, max(alpha, plate * in.opacity * rim));
}
