#pragma once

#import <Metal/Metal.h>

namespace vw::client {

/// Milliseconds that the graphics chip needs to do what `encode` asks for, on average of
/// `times` in a row. Waits for it.
template <typename Encode>
[[nodiscard]] double chip_ms(id<MTLCommandQueue> queue, int times, const Encode& encode) {
    id<MTLCommandBuffer> commands = [queue commandBuffer];
    for (int i = 0; i < times; ++i) {
        encode(commands);
    }
    [commands commit];
    [commands waitUntilCompleted];
    return (commands.GPUEndTime - commands.GPUStartTime) * 1000.0 / times;
}

}  // namespace vw::client
