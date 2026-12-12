#pragma once

#import <Metal/Metal.h>

namespace vw::client {

/// The pictures of grass, earth, rock, sand and snow that the land is covered with.
/// tools/ground/make_textures.py paints them.
class GroundTextures {
public:
    explicit GroundTextures(id<MTLDevice> device);

    /// For everything that draws land after this.
    void bind(id<MTLRenderCommandEncoder> encoder) const;

private:
    id<MTLTexture> color_;
    id<MTLTexture> slope_;
};

}  // namespace vw::client
