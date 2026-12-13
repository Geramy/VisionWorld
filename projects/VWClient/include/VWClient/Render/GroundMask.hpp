#pragma once

#import <Metal/Metal.h>

namespace vw::client {

/// Where the ground is what one sees, for both eyes. Shadows are drawn after all that is solid, so that the
/// chip never works out ground that somebody stands in front of. They lie a little nearer to the eye than
/// the ground, and without this they would fall on feet. It lives only inside the pass and takes no memory.
class GroundMask {
public:
    explicit GroundMask(id<MTLDevice> device) : device_(device) {}

    /// As large as `depth`, with as many layers, or `depth` itself where that has room for it.
    [[nodiscard]] id<MTLTexture> fitting(id<MTLTexture> depth);

private:
    id<MTLDevice> device_;
    id<MTLTexture> mask_;
};

}  // namespace vw::client
