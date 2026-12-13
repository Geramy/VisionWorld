#pragma once

#import <CompositorServices/CompositorServices.h>
#import <Metal/Metal.h>

#include <chrono>
#include <cstddef>

namespace vw::client {

/// Saves what we drew, before the system shows it, as pictures in the app's
/// Documents folder. For finding faults that only a headset has. Launch with
/// "-SaveFrames 3" to save three frames, two seconds apart. Only development builds do.
class FrameCapture {
public:
    explicit FrameCapture(id<MTLDevice> device);

    /// Call after drawing. Does nothing unless a frame is due.
    void encode(id<MTLCommandBuffer> commands, cp_drawable_t drawable);

private:
    void save_view(id<MTLCommandBuffer> commands, cp_drawable_t drawable, std::size_t view,
                   NSString* name) const;

    id<MTLDevice> device_;
    NSInteger frames_left_;
    NSInteger frames_saved_ = 0;
    std::chrono::steady_clock::time_point next_at_;
};

}  // namespace vw::client
