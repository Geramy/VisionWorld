#include <VWClient/Render/ShaderTypes.h>

#include "CloudNoise.h"

using namespace metal;

/// Writes the random numbers at the corners of one layer of noise: the ones at this moment
/// of change in red and the next in green.
kernel void cloud_noise(texture2d<float, access::write> numbers [[texture(0)]],
                        constant VWCloudNoise& noise [[buffer(0)]],
                        uint2 cell [[thread_position_in_grid]]) {
    if (cell.x >= numbers.get_width() || cell.y >= numbers.get_height()) {
        return;
    }
    numbers.write(float4(cell_value(uint3(cell, noise.now), noise.seed),
                         cell_value(uint3(cell, noise.next), noise.seed), 0.0, 0.0), cell);
}
