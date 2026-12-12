#include <metal_stdlib>

using namespace metal;

/// Sums and products, as shading a pixel is made of. See Yardstick.hpp before you touch it.
kernel void yardstick(device float* result [[buffer(0)]], uint id [[thread_position_in_grid]]) {
    float4 value = float4(id & 255, id >> 8, 1.0, 2.0) * 0.001;
    for (int i = 0; i < 256; ++i) {
        value = fract(value.yzwx * 1.3 + value * value.wxyz + 0.1);
    }
    result[id & 1023] = value.x + value.y + value.z + value.w;
}
