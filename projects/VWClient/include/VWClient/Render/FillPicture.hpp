#pragma once

#import <Metal/Metal.h>

namespace vw::client {

/// Runs the encoder's kernel for every pixel of `picture`. The simulator knows only whole
/// groups of threads, so some fall outside the picture; the kernel must ignore those.
inline void fill_picture(id<MTLComputeCommandEncoder> encoder, id<MTLTexture> picture) {
    constexpr NSUInteger kGroup = 8;
    const auto groups = [](NSUInteger pixels) { return (pixels + kGroup - 1) / kGroup; };
    [encoder setTexture:picture atIndex:0];
    [encoder dispatchThreadgroups:MTLSizeMake(groups(picture.width), groups(picture.height), 1)
            threadsPerThreadgroup:MTLSizeMake(kGroup, kGroup, 1)];
}

}  // namespace vw::client
