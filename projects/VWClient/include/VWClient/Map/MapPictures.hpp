#pragma once

#import <Metal/Metal.h>

namespace vw::client {

/// What every picture of land from above is made with.
class MapPictures {
public:
    static constexpr MTLPixelFormat kFormat = MTLPixelFormatRGBA8Unorm_sRGB;

    [[nodiscard]] static id<MTLTexture> make_picture(id<MTLDevice> device, NSUInteger pixels,
                                                     bool has_smaller_copies);
    enum class Laying {
        Alone,
        /// Over what is in the picture, with colours multiplied by alpha.
        OverOthers,
    };
    [[nodiscard]] static id<MTLRenderPipelineState> make_pipeline(
        id<MTLLibrary> library, NSString* vertex, NSString* fragment, Laying laying = Laying::Alone);

    /// Starts to draw into `picture`, which is empty then.
    [[nodiscard]] static id<MTLRenderCommandEncoder> begin(id<MTLCommandBuffer> commands,
                                                           id<MTLTexture> picture);
};

}  // namespace vw::client
