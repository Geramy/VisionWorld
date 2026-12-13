#pragma once

#import <Metal/Metal.h>

#include <chrono>

namespace vw::client {

/// Saves what we drew as pictures in the app's Documents folder, for looking at it where
/// nobody sits. Launch with "-SaveFrames 3" to save three frames, two seconds apart.
class ScreenCapture {
public:
    explicit ScreenCapture(id<MTLDevice> device);

    [[nodiscard]] static bool is_wanted();

    /// Call after drawing. Does nothing unless a frame is due.
    void encode(id<MTLCommandBuffer> commands, id<MTLTexture> color);

private:
    id<MTLDevice> device_;
    NSInteger frames_left_;
    NSInteger frames_saved_ = 0;
    std::chrono::steady_clock::time_point next_at_;
};

}  // namespace vw::client
