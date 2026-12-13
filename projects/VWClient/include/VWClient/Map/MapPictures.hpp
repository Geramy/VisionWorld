#pragma once

#import <Metal/Metal.h>

namespace vw::client {

/// What every picture of land from above is made with.
class MapPictures {
public:
    static constexpr MTLPixelFormat kFormat = MTLPixelFormatRGBA8Unorm_sRGB;

    [[nodiscard]] static id<MTLTexture> make_picture(id<MTLDevice> device, NSUInteger pixels,
                                                     bool has_smaller_copies);
    [[nodiscard]] static id<MTLRenderPipelineState> make_pipeline(id<MTLLibrary> library,
                                                                  NSString* vertex,
                                                                  NSString* fragment);

    /// Starts to draw into `picture`, which is empty then.
    [[nodiscard]] static id<MTLRenderCommandEncoder> begin(id<MTLCommandBuffer> commands,
                                                           id<MTLTexture> picture);
};

}  // namespace vw::client
