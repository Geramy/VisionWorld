#pragma once

#import <Metal/Metal.h>

namespace vw::client {

/// The pictures of grass, earth, rock, sand and snow that the land is covered with.
/// tools/ground/make_textures.py paints them.
class GroundTextures {
public:
    explicit GroundTextures(id<MTLDevice> device, NSURL* folder = NSBundle.mainBundle.resourceURL);

    /// Nothing to see: the land has only the average colours. Tells what the pictures cost.
    [[nodiscard]] static GroundTextures even(id<MTLDevice> device);

    /// For everything that draws land after this.
    void bind(id<MTLRenderCommandEncoder> encoder) const;

private:
    GroundTextures(id<MTLTexture> color, id<MTLTexture> slope) : color_(color), slope_(slope) {}

    id<MTLTexture> color_;
    id<MTLTexture> slope_;
};

}  // namespace vw::client
