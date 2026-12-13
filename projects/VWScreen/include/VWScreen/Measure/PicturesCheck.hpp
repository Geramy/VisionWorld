#pragma once

#import <Metal/Metal.h>

namespace vw::measure {

/// Whether a library of pictures gives memory back when its pictures go.
struct PicturesCheck {
    /// What the program returns.
    [[nodiscard]] static int run(id<MTLDevice> device);
};

}  // namespace vw::measure
