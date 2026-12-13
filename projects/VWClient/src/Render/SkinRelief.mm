#include <VWClient/Render/SkinRelief.hpp>

#include <VWClient/Render/FillPicture.hpp>
#include <VWClient/Render/PeopleShaderTypes.h>

namespace vw::client {
namespace {

id<MTLTexture> make_picture(id<MTLDevice> device) {
    MTLTextureDescriptor* descriptor =
        [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
                                                           width:VWSkinReliefPixels
                                                          height:VWSkinReliefPixels
                                                       mipmapped:YES];
    descriptor.usage = MTLTextureUsageShaderRead | MTLTextureUsageShaderWrite;
    descriptor.storageMode = MTLStorageModePrivate;
    id<MTLTexture> made = [device newTextureWithDescriptor:descriptor];
    made.label = @"Skin: relief";
    return made;
}

}  // namespace

SkinRelief::SkinRelief(id<MTLDevice> device, id<MTLLibrary> library) : picture_(make_picture(device)) {
    NSError* error = nil;
    id<MTLComputePipelineState> pipeline =
        [device newComputePipelineStateWithFunction:[library newFunctionWithName:@"skin_relief"] error:&error];
    NSCAssert(pipeline != nil, @"There is no pipeline for the relief of skin: %@", error);
    id<MTLCommandBuffer> commands = [[device newCommandQueue] commandBuffer];
    id<MTLComputeCommandEncoder> encoder = [commands computeCommandEncoder];
    [encoder setComputePipelineState:pipeline];
    fill_picture(encoder, picture_);
    [encoder endEncoding];
    id<MTLBlitCommandEncoder> smaller = [commands blitCommandEncoder];
    [smaller generateMipmapsForTexture:picture_];
    [smaller endEncoding];
    [commands commit];
    // Other queues do not wait for this one by themselves.
    [commands waitUntilCompleted];
}

void SkinRelief::bind(id<MTLRenderCommandEncoder> encoder) const {
    [encoder setFragmentTexture:picture_ atIndex:VWTextureIndexSkinRelief];
}

}  // namespace vw::client
