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
    uint is_companion [[flat]];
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
            plate.glow, plate.is_companion, 0, 0};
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
    float text_x = in.corner.x;
    if (in.is_companion) {
        constexpr float text_shift = VWCompanionPlateInset * 0.5;
        text_x = (place.x - text_shift) / (in.half_width - text_shift);
    }
    const float2 uv = 0.5 + 0.5 * float2(text_x, -in.corner.y) * in.used;
    const float letters = pictures.sample(smooth, uv, in.picture).r * step(-1.0, text_x);

    // Also quiet words must show, over grass as well as over snow.
    const float speaks = saturate(2.0 * in.glow);
    const float backing = in.is_companion ? 0.95 : mix(0.5, 0.9, speaks);
    const float alpha = plate * in.opacity * mix(backing, 1.0, letters);
    // Nothing there must not hide what is behind.
    if (alpha < 0.01) {
        discard_fragment();
    }
    const float inside = smoothstep(in.round - 0.14, in.round - 0.20, from_corner);
    const float rim = speaks * (1.0 - inside);
    const float3 ground = mix(float3(0.012), float3(0.02, 0.22, 0.08), speaks);
    if (in.is_companion) {
        const float2 icon = place - float2(0.72 - in.half_width, -0.02);
        const float fruit = 1.0 - smoothstep(0.95, 1.05, length(icon * float2(4.5, 5.8)));
        const float leaf = 1.0 - smoothstep(0.90, 1.10,
            length((icon - float2(0.07, 0.19)) * float2(8.5, 13.0)));
        const float3 yellow = float3(1.0, 0.86, 0.22);
        const float3 color = mix(float3(0.013, 0.11, 0.034), yellow, max(letters, fruit));
        return float4(mix(color, float3(0.46, 0.80, 0.35), leaf), alpha);
    }
    const float3 color = mix(mix(ground, float3(0.95), letters), float3(0.15, 1.0, 0.40), rim);
    return float4(color, alpha);
}
