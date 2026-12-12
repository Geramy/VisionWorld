#include <VWClient/Render/GroundTextures.hpp>

#include <VWClient/Render/ShaderTypes.h>

#import <MetalKit/MetalKit.h>

namespace vw::client {
namespace {

id<MTLTexture> load(id<MTLDevice> device, NSString* name) {
    NSURL* file = [NSBundle.mainBundle URLForResource:name withExtension:@"ktx"];
    NSCAssert(file != nil, @"The app has no texture %@", name);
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

}  // namespace

GroundTextures::GroundTextures(id<MTLDevice> device)
    : color_(load(device, @"ground-color")), slope_(load(device, @"ground-slope")) {}

void GroundTextures::bind(id<MTLRenderCommandEncoder> encoder) const {
    [encoder setFragmentTexture:color_ atIndex:VWTextureIndexGroundColor];
    [encoder setFragmentTexture:slope_ atIndex:VWTextureIndexGroundSlope];
}

}  // namespace vw::client
