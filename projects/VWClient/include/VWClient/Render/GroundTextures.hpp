#pragma once

#import <Metal/Metal.h>

#include <array>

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

    /// For everything that draws land after this. `reads` is that of GraphicsChoice.
    void bind(id<MTLRenderCommandEncoder> encoder, int reads) const;
    /// With the usual number of reads.
    void bind(id<MTLComputeCommandEncoder> encoder) const;

private:
    GroundTextures(id<MTLDevice> device, id<MTLTexture> detail);

    id<MTLTexture> detail_;
    /// For 1, 2, 4, 8 and 16 reads.
    std::array<id<MTLSamplerState>, 5> samplers_;
};

}  // namespace vw::client
