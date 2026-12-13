#include <VWClient/Models/ModelPicture.hpp>

#import <CoreGraphics/CoreGraphics.h>
#import <Foundation/Foundation.h>
#import <ImageIO/ImageIO.h>

#include <algorithm>
#include <bit>
#include <memory>
#include <type_traits>

namespace vw::client {
namespace {

struct Release {
    void operator()(CFTypeRef thing) const { CFRelease(thing); }
};
template <typename Ref>
using Owned = std::unique_ptr<std::remove_pointer_t<Ref>, Release>;

Owned<CGImageRef> unpack(ByteView file, std::size_t longest_side) {
    NSData* data = [NSData dataWithBytes:file.data() length:file.size()];
    const Owned<CGImageSourceRef> source{CGImageSourceCreateWithData((__bridge CFDataRef)data, nullptr)};
    if (!source) {
        return nullptr;
    }
    NSDictionary* options = @{
        (__bridge NSString*)kCGImageSourceCreateThumbnailFromImageAlways : @YES,
        (__bridge NSString*)kCGImageSourceCreateThumbnailWithTransform : @NO,
        (__bridge NSString*)kCGImageSourceThumbnailMaxPixelSize : @(longest_side),
    };
    return Owned<CGImageRef>{
        CGImageSourceCreateThumbnailAtIndex(source.get(), 0, (__bridge CFDictionaryRef)options)};
}

}  // namespace

id<MTLTexture> ModelPicture::read(id<MTLDevice> device, ByteView file, bool is_color,
                                  std::size_t longest_side) {
    constexpr std::size_t kBytes = 4;
    auto image = unpack(file, longest_side);
    if (!image) {
        return nil;
    }
    const Owned<CGColorSpaceRef> screen{CGColorSpaceCreateWithName(kCGColorSpaceSRGB)};
    if (!is_color && CGColorSpaceGetNumberOfComponents(CGImageGetColorSpace(image.get())) == 3) {
        // Slopes are numbers and must not be fitted to a screen.
        image.reset(CGImageCreateCopyWithColorSpace(image.get(), screen.get()));
    }
    const auto width = CGImageGetWidth(image.get());
    const auto height = CGImageGetHeight(image.get());
    NSMutableData* pixels = [NSMutableData dataWithLength:width * height * kBytes];
    const Owned<CGContextRef> canvas{CGBitmapContextCreate(
        pixels.mutableBytes, width, height, 8, width * kBytes, screen.get(),
        static_cast<std::uint32_t>(kCGImageAlphaPremultipliedLast) | kCGBitmapByteOrder32Big)};
    if (!canvas) {
        return nil;
    }
    CGContextSetBlendMode(canvas.get(), kCGBlendModeCopy);
    CGContextDrawImage(canvas.get(), CGRectMake(0, 0, static_cast<CGFloat>(width), static_cast<CGFloat>(height)),
                       image.get());

    MTLTextureDescriptor* descriptor = [MTLTextureDescriptor
        texture2DDescriptorWithPixelFormat:is_color ? MTLPixelFormatRGBA8Unorm_sRGB : MTLPixelFormatRGBA8Unorm
                                     width:width
                                    height:height
                                 mipmapped:YES];
    id<MTLTexture> texture = [device newTextureWithDescriptor:descriptor];
    [texture replaceRegion:MTLRegionMake2D(0, 0, width, height)
               mipmapLevel:0
                 withBytes:pixels.bytes
               bytesPerRow:width * kBytes];
    return texture;
}

}  // namespace vw::client
