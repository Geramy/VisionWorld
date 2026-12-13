#pragma once

#import <CompositorServices/CompositorServices.h>
#import <Metal/Metal.h>

#include <cstddef>

namespace vw::client {

/// The pictures for the eyes that the system hands out for each frame.
class DrawableViews {
public:
    [[nodiscard]] static std::size_t count(cp_drawable_t drawable);
    [[nodiscard]] static MTLRenderPassDescriptor* make_pass(cp_drawable_t drawable);
    /// Draws everything that follows once for each eye.
    static void set(id<MTLRenderCommandEncoder> encoder, cp_drawable_t drawable);
};

}  // namespace vw::client
