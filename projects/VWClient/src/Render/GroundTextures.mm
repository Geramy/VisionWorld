#include <VWClient/Render/GroundTextures.hpp>

#include <VWClient/Render/ShaderTypes.h>

#import <MetalKit/MetalKit.h>

namespace vw::client {
namespace {

id<MTLTexture> load(id<MTLDevice> device, NSURL* folder, NSString* name) {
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

GroundTextures::GroundTextures(id<MTLDevice> device, NSURL* folder)
    : color_(load(device, folder, @"ground-color.ktx")),
      slope_(load(device, folder, @"ground-slope.ktx")) {}

GroundTextures GroundTextures::even(id<MTLDevice> device) {
    // The shader takes a quarter as the average brightness, and a half as level ground.
    return {make_even(device, 0xFF40'4040), make_even(device, 0x8080'8080)};
}

void GroundTextures::bind(id<MTLRenderCommandEncoder> encoder) const {
    [encoder setFragmentTexture:color_ atIndex:VWTextureIndexGroundColor];
    [encoder setFragmentTexture:slope_ atIndex:VWTextureIndexGroundSlope];
}

}  // namespace vw::client
