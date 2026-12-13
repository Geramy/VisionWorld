#pragma once

#include <metal_stdlib>

/// The light, half clear look of everything flat that hangs in the view. All colors are linear.
namespace glass {

/// White letters on both keep a contrast of 4 before snow.
constant float4 kGround = float4(0.08, 0.08, 0.083, 0.90);
constant float4 kButton = float4(0.14, 0.14, 0.143, 0.92);
constant float4 kPressed = float4(0.45, 0.45, 0.46, 0.90);
/// A switch that is on, with the share of its light that a symbol on it keeps.
constant float4 kLit = float4(0.80, 0.80, 0.80, 0.95);
constant float kSymbolOnLit = 0.02;
constant float3 kRim = float3(1.0);
constant float kRimAtTop = 0.75;
constant float kRimAtBottom = 0.25;

/// `ground` with a fine rim, brighter at the top as if light fell on it. `inside` is how far it
/// is to the edge of the shape, negative beyond it, and `rim` is the rim's width, in the same
/// unit. `up` goes from -1 to 1.
inline float4 with_rim(float4 ground, float inside, float rim, float up) {
    const float pixel = metal::fwidth(inside);
    const float strength = (1.0 - metal::smoothstep(rim - pixel, rim + pixel, inside)) *
                           metal::mix(kRimAtBottom, kRimAtTop, metal::saturate(0.5 + 0.5 * up));
    const float covered = metal::smoothstep(-pixel, pixel, inside);
    return float4(metal::mix(ground.rgb, kRim, strength), metal::mix(ground.a, 1.0, strength) * covered);
}

}  // namespace glass
