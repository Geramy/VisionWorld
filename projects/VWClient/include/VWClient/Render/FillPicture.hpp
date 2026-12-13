#pragma once

#import <Metal/Metal.h>

namespace vw::client {

/// Runs the encoder's kernel for every pixel of `picture`. The simulator knows only whole
/// groups of threads, so some fall outside the picture; the kernel must ignore those.
/// With `square` it runs only once for each square of so many pixels.
inline void fill_picture(id<MTLComputeCommandEncoder> encoder, id<MTLTexture> picture, NSUInteger square = 1) {
    constexpr NSUInteger kGroup = 8;
    const auto groups = [square](NSUInteger pixels) { return (pixels + square * kGroup - 1) / (square * kGroup); };
    [encoder setTexture:picture atIndex:0];
    [encoder dispatchThreadgroups:MTLSizeMake(groups(picture.width), groups(picture.height), 1)
            threadsPerThreadgroup:MTLSizeMake(kGroup, kGroup, 1)];
}

}  // namespace vw::client
