#pragma once

#import <Metal/Metal.h>

namespace vw::client {

/// A fixed piece of work for the graphics chip. Its time tells how fast the chip was while
/// something else was measured. Never change it: earlier numbers were compared with it.
class Yardstick {
public:
    Yardstick(id<MTLDevice> device, id<MTLLibrary> library);

    void encode(id<MTLCommandBuffer> commands) const;

private:
    id<MTLComputePipelineState> pipeline_;
    id<MTLBuffer> result_;
};

}  // namespace vw::client
