#include <metal_stdlib>

/// See PaintablePipeline.
fragment float4 painted_fragment() {
    return float4(0.2, 0.3, 0.2, 1.0);
}

/// For what one sees through. The compiler must not know how much: with a fixed 1 the chip would
/// skip all that lies behind it, and the picture would seem to cost nothing.
fragment float4 painted_glass_fragment(float4 place [[position]]) {
    return float4(0.2, 0.3, 0.2, 0.25 + 1e-6 * place.x);
}
