#include <metal_stdlib>

using namespace metal;

/// The smallest size of each picture, which is a single pixel.
kernel void picture_means(texture2d_array<float, access::read> shelf [[texture(0)]],
                          device float4* means [[buffer(0)]],
                          uint layer [[thread_position_in_grid]]) {
    means[layer] = layer < shelf.get_array_size()
                       ? shelf.read(uint2(0), layer, shelf.get_num_mip_levels() - 1) : float4(1.0);
}
