#include <VWClient/Render/GroundTextures.hpp>

#include <VWClient/Render/ShaderTypes.h>

#import <MetalKit/MetalKit.h>

#include <bit>

namespace vw::client {
namespace {

/// One pixel for every kind of ground.
id<MTLTexture> make_even(id<MTLDevice> device, std::uint32_t pixel) {
    constexpr NSUInteger kKinds = VWGroundSnow + 1;
    MTLTextureDescriptor* descriptor =
        [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
                                                           width:1
                                                          height:1
                                                       mipmapped:NO];
    descriptor.textureType = MTLTextureType2DArray;
    descriptor.arrayLength = kKinds;
    id<MTLTexture> texture = [device newTextureWithDescriptor:descriptor];
    for (NSUInteger kind = 0; kind < kKinds; ++kind) {
        [texture replaceRegion:MTLRegionMake2D(0, 0, 1, 1)
                   mipmapLevel:0
                         slice:kind
                     withBytes:&pixel
                   bytesPerRow:sizeof(pixel)
                 bytesPerImage:0];
    }
    return texture;
}

constexpr unsigned kUsualReads = 4;

id<MTLSamplerState> make_sampler(id<MTLDevice> device, NSUInteger reads) {
    MTLSamplerDescriptor* descriptor = [MTLSamplerDescriptor new];
    descriptor.minFilter = MTLSamplerMinMagFilterLinear;
    descriptor.magFilter = MTLSamplerMinMagFilterLinear;
    descriptor.mipFilter = MTLSamplerMipFilterLinear;
    descriptor.sAddressMode = MTLSamplerAddressModeRepeat;
    descriptor.tAddressMode = MTLSamplerAddressModeRepeat;
    descriptor.maxAnisotropy = reads;
    return [device newSamplerStateWithDescriptor:descriptor];
}

}  // namespace

GroundTextures::GroundTextures(id<MTLDevice> device, id<MTLTexture> detail) : detail_(detail) {
    for (std::size_t i = 0; i < samplers_.size(); ++i) {
        samplers_[i] = make_sampler(device, NSUInteger{1} << i);
    }
}

id<MTLTexture> GroundTextures::load(id<MTLDevice> device, NSURL* folder, NSString* name) {
    NSURL* file = [folder URLByAppendingPathComponent:name];
    NSError* error = nil;
    id<MTLTexture> texture = [[[MTKTextureLoader alloc] initWithDevice:device]
        newTextureWithContentsOfURL:file
                            options:@{
                                MTKTextureLoaderOptionTextureStorageMode : @(MTLStorageModePrivate)
                            }
                              error:&error];
    NSCAssert(texture != nil, @"Texture %@ failed: %@", name, error);
    return texture;
}

GroundTextures::GroundTextures(id<MTLDevice> device, NSURL* folder)
    : GroundTextures(device, load(device, folder, @"ground-detail.ktx")) {}

GroundTextures GroundTextures::even(id<MTLDevice> device) {
    // In the order alpha, blue, green, red: level, no hue, a quarter as the average brightness, level.
    return GroundTextures{device, make_even(device, 0x8080'4080)};
}

void GroundTextures::bind(id<MTLRenderCommandEncoder> encoder, int reads) const {
    [encoder setFragmentTexture:detail_ atIndex:VWTextureIndexGroundDetail];
    [encoder setFragmentSamplerState:samplers_[static_cast<std::size_t>(std::countr_zero(static_cast<unsigned>(reads)))]
                             atIndex:VWSamplerIndexGround];
}

void GroundTextures::bind(id<MTLComputeCommandEncoder> encoder) const {
    [encoder setTexture:detail_ atIndex:VWTextureIndexGroundDetail];
    [encoder setSamplerState:samplers_[static_cast<std::size_t>(std::countr_zero(kUsualReads))] atIndex:VWSamplerIndexGround];
}

}  // namespace vw::client
