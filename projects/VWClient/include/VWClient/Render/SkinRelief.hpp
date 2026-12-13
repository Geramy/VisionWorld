#pragma once

#import <Metal/Metal.h>

namespace vw::client {

/// The pores and the fine lines of skin, worked out once when the app starts. All people share
/// them: at arm's length they are finer than anything in the picture of somebody's own skin.
class SkinRelief {
public:
    SkinRelief(id<MTLDevice> device, id<MTLLibrary> library);

    /// For everybody who is drawn after this.
    void bind(id<MTLRenderCommandEncoder> encoder) const;

private:
    id<MTLTexture> picture_;
};

}  // namespace vw::client
