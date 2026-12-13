#pragma once

#import <Metal/Metal.h>

namespace vw::client {

/// The detail of grass, earth, rock, sand and snow that the land is covered with: brightness,
/// hue and slopes in one picture, so that a pixel reads only once. tools/ground/make_textures.py
/// paints them.
class GroundTextures {
public:
    explicit GroundTextures(id<MTLDevice> device, NSURL* folder = NSBundle.mainBundle.resourceURL);

    /// A picture from a file.
    [[nodiscard]] static id<MTLTexture> load(id<MTLDevice> device, NSURL* folder, NSString* name);

    /// Nothing to see: the land has only the average colours. Tells what the pictures cost.
    [[nodiscard]] static GroundTextures even(id<MTLDevice> device);

    /// For everything that draws land after this.
    void bind(id<MTLRenderCommandEncoder> encoder) const;
    void bind(id<MTLComputeCommandEncoder> encoder) const;

private:
    explicit GroundTextures(id<MTLTexture> detail) : detail_(detail) {}

    id<MTLTexture> detail_;
};

}  // namespace vw::client
