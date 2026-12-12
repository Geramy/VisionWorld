#include "Noise.h"

using namespace metal;

/// Writes the random number of every cell of one noise of the ground.
kernel void ground_noise(texture2d<float, access::write> numbers [[texture(0)]],
                         uint2 cell [[thread_position_in_grid]]) {
    if (cell.x >= numbers.get_width() || cell.y >= numbers.get_height()) {
        return;
    }
    numbers.write(hash(float2(cell)), cell);
}
