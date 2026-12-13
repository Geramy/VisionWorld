#include <VWClient/Render/GroundTextures.hpp>

#include <VWClient/Render/ShaderTypes.h>

#import <MetalKit/MetalKit.h>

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

}  // namespace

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
    : detail_(load(device, folder, @"ground-detail.ktx")) {}

GroundTextures GroundTextures::even(id<MTLDevice> device) {
    // In the order alpha, blue, green, red: level, no hue, a quarter as the average brightness, level.
    return GroundTextures{make_even(device, 0x8080'4080)};
}

void GroundTextures::bind(id<MTLRenderCommandEncoder> encoder) const {
    [encoder setFragmentTexture:detail_ atIndex:VWTextureIndexGroundDetail];
}

void GroundTextures::bind(id<MTLComputeCommandEncoder> encoder) const {
    [encoder setTexture:detail_ atIndex:VWTextureIndexGroundDetail];
}

}  // namespace vw::client
