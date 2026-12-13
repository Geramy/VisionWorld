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

Owned<CGImageRef> image_in(ByteView file, std::size_t longest_side) {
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

scan::Pixels ModelPicture::unpack(ByteView file, bool is_color, std::size_t longest_side) {
    auto image = image_in(file, longest_side);
    if (!image) {
        return {};
    }
    const Owned<CGColorSpaceRef> screen{CGColorSpaceCreateWithName(kCGColorSpaceSRGB)};
    if (!is_color && CGColorSpaceGetNumberOfComponents(CGImageGetColorSpace(image.get())) == 3) {
        // Slopes are numbers and must not be fitted to a screen.
        image.reset(CGImageCreateCopyWithColorSpace(image.get(), screen.get()));
    }
    scan::Pixels pixels{static_cast<std::uint32_t>(CGImageGetWidth(image.get())),
                        static_cast<std::uint32_t>(CGImageGetHeight(image.get())),
                        {}};
    pixels.points.resize(std::size_t{pixels.width} * pixels.height);
    const Owned<CGContextRef> canvas{CGBitmapContextCreate(
        pixels.points.data(), pixels.width, pixels.height, 8, pixels.width * sizeof(pixels.points.front()),
        screen.get(), static_cast<std::uint32_t>(kCGImageAlphaPremultipliedLast) | kCGBitmapByteOrder32Big)};
    if (!canvas) {
        return {};
    }
    CGContextSetBlendMode(canvas.get(), kCGBlendModeCopy);
    CGContextDrawImage(canvas.get(), CGRectMake(0, 0, pixels.width, pixels.height), image.get());
    return pixels;
}

void ModelPicture::make_plain(scan::Pixels& pixels) {
    for (auto& point : pixels.points) {
        for (std::size_t i = 0; i < 3 && point[3] > 0 && point[3] < 255; ++i) {
            point[i] = static_cast<std::uint8_t>(std::min(255, (point[i] * 255 + point[3] / 2) / point[3]));
        }
    }
}

id<MTLTexture> ModelPicture::read(id<MTLDevice> device, ByteView file, bool is_color,
                                  std::size_t longest_side) {
    const auto pixels = unpack(file, is_color, longest_side);
    if (pixels.points.empty()) {
        return nil;
    }
    MTLTextureDescriptor* descriptor = [MTLTextureDescriptor
        texture2DDescriptorWithPixelFormat:is_color ? MTLPixelFormatRGBA8Unorm_sRGB : MTLPixelFormatRGBA8Unorm
                                     width:pixels.width
                                    height:pixels.height
                                 mipmapped:YES];
    id<MTLTexture> texture = [device newTextureWithDescriptor:descriptor];
    [texture replaceRegion:MTLRegionMake2D(0, 0, pixels.width, pixels.height)
               mipmapLevel:0
                 withBytes:pixels.points.data()
               bytesPerRow:pixels.width * sizeof(pixels.points.front())];
    return texture;
}

}  // namespace vw::client
