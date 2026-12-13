#include <VWClient/Render/GroundMask.hpp>

#include <VWClient/Render/PipelineFactory.hpp>

namespace vw::client {

id<MTLTexture> GroundMask::fitting(id<MTLTexture> color) {
    if (mask_.width == color.width && mask_.height == color.height && mask_.arrayLength == color.arrayLength) {
        return mask_;
    }
    MTLTextureDescriptor* descriptor =
        [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:PipelineFactory::Formats::kGround
                                                           width:color.width
                                                          height:color.height
                                                       mipmapped:NO];
    descriptor.textureType = color.textureType;
    descriptor.arrayLength = color.arrayLength;
    descriptor.usage = MTLTextureUsageRenderTarget;
    descriptor.storageMode = MTLStorageModeMemoryless;
    mask_ = [device_ newTextureWithDescriptor:descriptor];
    mask_.label = @"Where the ground is seen";
    return mask_;
}

}  // namespace vw::client
