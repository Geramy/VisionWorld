#pragma once

#import <Metal/Metal.h>

namespace vw::client {

/// Runs the encoder's kernel for every pixel of `picture`. The simulator knows only whole
/// groups of threads, so some fall outside the picture; the kernel must ignore those.
/// With `sides` it runs only for a part that is so many times smaller each way, and the kernel must know which.
inline void fill_picture(id<MTLComputeCommandEncoder> encoder, id<MTLTexture> picture, NSUInteger sides = 1) {
    constexpr NSUInteger kGroup = 8;
    const auto groups = [sides](NSUInteger pixels) { return (pixels / sides + kGroup - 1) / kGroup; };
    [encoder setTexture:picture atIndex:0];
    [encoder dispatchThreadgroups:MTLSizeMake(groups(picture.width), groups(picture.height), 1)
            threadsPerThreadgroup:MTLSizeMake(kGroup, kGroup, 1)];
}

}  // namespace vw::client
