#include <VWClient/Map/MapSheetPass.hpp>

#include <VWClientCore/Map/MapSheet.hpp>

namespace vw::client {
namespace {

constexpr MTLPixelFormat kFormat = MTLPixelFormatRGBA8Unorm_sRGB;

id<MTLRenderPipelineState> make_pipeline(id<MTLDevice> device) {
    id<MTLLibrary> library = [device newDefaultLibrary];
    MTLRenderPipelineDescriptor* descriptor = [MTLRenderPipelineDescriptor new];
    descriptor.label = @"map_land";
    descriptor.vertexFunction = [library newFunctionWithName:@"map_built_in_vertex"];
    descriptor.fragmentFunction = [library newFunctionWithName:@"map_land_fragment"];
    descriptor.colorAttachments[0].pixelFormat = kFormat;
    NSError* error = nil;
    id<MTLRenderPipelineState> pipeline = [device newRenderPipelineStateWithDescriptor:descriptor
                                                                                 error:&error];
    NSCAssert(pipeline != nil, @"The pipeline for the map failed: %@", error);
    return pipeline;
}

id<MTLTexture> make_picture(id<MTLDevice> device) {
    MTLTextureDescriptor* descriptor =
        [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:kFormat
                                                           width:MapSheet::kPixelsPerSide
                                                          height:MapSheet::kPixelsPerSide
                                                       mipmapped:YES];
    descriptor.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
    descriptor.storageMode = MTLStorageModePrivate;
    return [device newTextureWithDescriptor:descriptor];
}

}  // namespace

MapSheetPass::MapSheetPass(id<MTLDevice> device)
    : pipeline_(make_pipeline(device)), picture_(make_picture(device)) {}

void MapSheetPass::draw(id<MTLCommandBuffer> commands, const MapMoment& moment,
                        const TerrainPass& land, const MapLens::Place& middle) const {
    MTLRenderPassDescriptor* pass = [MTLRenderPassDescriptor renderPassDescriptor];
    pass.colorAttachments[0].texture = picture_;
    pass.colorAttachments[0].loadAction = MTLLoadActionClear;
    pass.colorAttachments[0].storeAction = MTLStoreActionStore;
    pass.colorAttachments[0].clearColor = MTLClearColorMake(0, 0, 0, 0);

    id<MTLRenderCommandEncoder> encoder = [commands renderCommandEncoderWithDescriptor:pass];
    encoder.label = @"Land from above";
    const VWMapSheet sheet{{middle.x, middle.z}, MapSheet::kMetres, moment.sea_level,
                           moment.ground_offset};
    [encoder setVertexBytes:&sheet length:sizeof(sheet) atIndex:VWMapBufferIndexSheet];
    [encoder setFragmentBytes:&sheet length:sizeof(sheet) atIndex:VWMapBufferIndexSheet];
    [encoder setRenderPipelineState:pipeline_];
    land.draw(encoder);
    [encoder endEncoding];

    id<MTLBlitCommandEncoder> blit = [commands blitCommandEncoder];
    [blit generateMipmapsForTexture:picture_];
    [blit endEncoding];
}

}  // namespace vw::client
