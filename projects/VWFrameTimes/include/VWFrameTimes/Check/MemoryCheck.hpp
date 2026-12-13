#pragma once

#import <Metal/Metal.h>

namespace vw::frame_times {

/// Fails when the graphics chip reads something else from FrameMemory than was written for it:
/// with all frames on their way, with memory that is full to the last byte, and while it grows.
class MemoryCheck {
public:
    explicit MemoryCheck(id<MTLDevice> device) : device_(device), queue_([device newCommandQueue]) {}

    [[nodiscard]] bool run();

private:
    id<MTLDevice> device_;
    id<MTLCommandQueue> queue_;
};

}  // namespace vw::frame_times
