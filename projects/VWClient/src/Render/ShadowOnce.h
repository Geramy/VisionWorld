#pragma once

#include <metal_stdlib>

constant half3 kShadowShade = half3(0.02h, 0.03h, 0.05h);

/// Puts a shadow on what is already drawn, so that where several lie over each other only the strongest
/// counts: they all keep the same sun away. What was kept away before is what the picture's alpha lacks,
/// as everything solid leaves 1 there. So the pipeline must not blend, and no solid thing may follow.
inline half4 shadowed_once(half4 seen, half strength) {
    const half before = 1.0h - seen.a;
    const half strongest = metal::max(before, strength);
    const half more = (strongest - before) / metal::max(seen.a, 0.01h);
    return half4(metal::mix(seen.rgb, kShadowShade, more), 1.0h - strongest);
}
