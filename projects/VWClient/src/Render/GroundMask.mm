#include <VWClient/Render/GroundMask.hpp>

#include <VWClient/Render/PipelineFactory.hpp>

namespace vw::client {

id<MTLTexture> GroundMask::fitting(id<MTLTexture> depth) {
    const auto format = PipelineFactory::Formats::ground_beside(depth.pixelFormat);
    if (format == depth.pixelFormat) {
        return depth;
    }
    if (mask_.width == depth.width && mask_.height == depth.height && mask_.arrayLength == depth.arrayLength) {
        return mask_;
    }
    MTLTextureDescriptor* descriptor =
        [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format
                                                           width:depth.width
                                                          height:depth.height
                                                       mipmapped:NO];
    descriptor.textureType = depth.textureType;
    descriptor.arrayLength = depth.arrayLength;
    descriptor.usage = MTLTextureUsageRenderTarget;
    descriptor.storageMode = MTLStorageModeMemoryless;
    mask_ = [device_ newTextureWithDescriptor:descriptor];
    mask_.label = @"Where the ground is seen";
    return mask_;
}

}  // namespace vw::client
