#include <VWClient/Render/GroundNoise.hpp>

#include <VWClient/Render/FillPicture.hpp>

namespace vw::client {
namespace {

/// Cells until the pattern repeats, in the order of VWGroundNoise.
constexpr std::array<NSUInteger, VWGroundNoises> kPeriods{
    VWGroundPeriodMetres / 16, VWGroundPeriodMetres * 5 / 16, VWGroundPeriodMetres * 7 / 4,
    VWGroundPeriodMetres,      VWGroundPeriodMetres / 8,      VWGroundPeriodMetres / 64,
    VWGroundPeriodMetres / 512};

id<MTLTexture> make_texture(id<MTLDevice> device, NSUInteger period) {
    MTLTextureDescriptor* descriptor =
        [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatR16Unorm
                                                           width:period
                                                          height:period
                                                       mipmapped:NO];
    descriptor.usage = MTLTextureUsageShaderRead | MTLTextureUsageShaderWrite;
    descriptor.storageMode = MTLStorageModePrivate;
    id<MTLTexture> made = [device newTextureWithDescriptor:descriptor];
    made.label = @"Ground: noise";
    return made;
}

}  // namespace

GroundNoise::GroundNoise(id<MTLDevice> device, id<MTLLibrary> library) {
    NSError* error = nil;
    id<MTLComputePipelineState> pipeline =
        [device newComputePipelineStateWithFunction:[library newFunctionWithName:@"ground_noise"]
                                              error:&error];
    NSCAssert(pipeline != nil, @"There is no pipeline for the ground's noise: %@", error);
    id<MTLCommandBuffer> commands = [[device newCommandQueue] commandBuffer];
    id<MTLComputeCommandEncoder> encoder = [commands computeCommandEncoder];
    [encoder setComputePipelineState:pipeline];
    for (std::size_t i = 0; i < numbers_.size(); ++i) {
        numbers_[i] = make_texture(device, kPeriods[i]);
        fill_picture(encoder, numbers_[i]);
    }
    [encoder endEncoding];
    [commands commit];
    // Other queues do not wait for this one by themselves.
    [commands waitUntilCompleted];
}

void GroundNoise::bind(id<MTLRenderCommandEncoder> encoder) const {
    [encoder setFragmentTextures:numbers_.data()
                       withRange:NSMakeRange(VWTextureIndexGroundNoise, numbers_.size())];
}

void GroundNoise::bind(id<MTLComputeCommandEncoder> encoder) const {
    [encoder setTextures:numbers_.data() withRange:NSMakeRange(VWTextureIndexGroundNoise, numbers_.size())];
}

}  // namespace vw::client
