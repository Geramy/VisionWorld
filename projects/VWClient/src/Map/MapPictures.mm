#include <VWClient/Map/MapPictures.hpp>

namespace vw::client {

id<MTLTexture> MapPictures::make_picture(id<MTLDevice> device, NSUInteger pixels,
                                         bool has_smaller_copies) {
    MTLTextureDescriptor* descriptor =
        [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:kFormat
                                                           width:pixels
                                                          height:pixels
                                                       mipmapped:has_smaller_copies];
    descriptor.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
    descriptor.storageMode = MTLStorageModePrivate;
    id<MTLTexture> made = [device newTextureWithDescriptor:descriptor];
    made.label = @"Map: picture";
    return made;
}

id<MTLRenderPipelineState> MapPictures::make_pipeline(id<MTLLibrary> library, NSString* vertex,
                                                      NSString* fragment, Laying laying) {
    MTLRenderPipelineDescriptor* descriptor = [MTLRenderPipelineDescriptor new];
    descriptor.label = vertex;
    descriptor.vertexFunction = [library newFunctionWithName:vertex];
    descriptor.fragmentFunction = [library newFunctionWithName:fragment];
    descriptor.colorAttachments[0].pixelFormat = kFormat;
    if (laying == Laying::OverOthers) {
        descriptor.colorAttachments[0].blendingEnabled = YES;
        descriptor.colorAttachments[0].destinationRGBBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
        descriptor.colorAttachments[0].destinationAlphaBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
    }
    NSError* error = nil;
    id<MTLRenderPipelineState> pipeline = [library.device newRenderPipelineStateWithDescriptor:descriptor
                                                                                 error:&error];
    NSCAssert(pipeline != nil, @"Pipeline %@ failed: %@", vertex, error);
    return pipeline;
}

id<MTLRenderCommandEncoder> MapPictures::begin(id<MTLCommandBuffer> commands,
                                               id<MTLTexture> picture) {
    MTLRenderPassDescriptor* pass = [MTLRenderPassDescriptor renderPassDescriptor];
    pass.colorAttachments[0].texture = picture;
    pass.colorAttachments[0].loadAction = MTLLoadActionClear;
    pass.colorAttachments[0].storeAction = MTLStoreActionStore;
    pass.colorAttachments[0].clearColor = MTLClearColorMake(0, 0, 0, 0);
    id<MTLRenderCommandEncoder> encoder = [commands renderCommandEncoderWithDescriptor:pass];
    encoder.label = @"Land from above";
    return encoder;
}

}  // namespace vw::client
