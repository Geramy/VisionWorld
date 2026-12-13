#include <VWClient/Look/SkinPicture.hpp>

#include <VWClient/Models/ModelPicture.hpp>
#include <VWShared/Things/ImportLimits.hpp>

#import <CoreGraphics/CoreGraphics.h>
#import <ImageIO/ImageIO.h>

#include <utility>
#include <vector>

namespace vw::client {
namespace {

constexpr std::uint32_t kSide = SkinPicture::kFineSide / 2;

constexpr const char* kSaveAsPng = "This is not a picture that can be read. Save it as .png.";

NSDictionary* facts_of(NSData* data) {
    CGImageSourceRef source = CGImageSourceCreateWithData((__bridge CFDataRef)data, nullptr);
    if (source == nullptr) {
        return nil;
    }
    NSDictionary* facts = CFBridgingRelease(CGImageSourceCopyPropertiesAtIndex(source, 0, nullptr));
    CFRelease(source);
    return facts;
}

/// Before any of it is unpacked.
std::string problem_of(NSData* data) {
    NSDictionary* facts = facts_of(data);
    const auto wide = [facts[(__bridge NSString*)kCGImagePropertyPixelWidth] longValue];
    const auto high = [facts[(__bridge NSString*)kCGImagePropertyPixelHeight] longValue];
    if (wide <= 0 || high <= 0) {
        return kSaveAsPng;
    }
    if (wide != high) {
        return "A skin is square, and this picture is " + std::to_string(wide) + " x " + std::to_string(high) +
               ". Save it as 1024 x 1024 or 2048 x 2048.";
    }
    return wide > long{things::ImportLimits::kOpenedPictureSide}
               ? "This picture is too large. Save it as 2048 x 2048."
               : "";
}

id<MTLTexture> texture_of(id<MTLDevice> device, const scan::Pixels& pixels) {
    MTLTextureDescriptor* descriptor = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm_sRGB
                                                                                          width:pixels.width
                                                                                         height:pixels.height
                                                                                      mipmapped:NO];
    id<MTLTexture> made = [device newTextureWithDescriptor:descriptor];
    [made replaceRegion:MTLRegionMake2D(0, 0, pixels.width, pixels.height)
            mipmapLevel:0
              withBytes:pixels.points.data()
            bytesPerRow:pixels.width * sizeof(pixels.points.front())];
    return made;
}

}  // namespace

SkinPicture::Read SkinPicture::read(NSURL* file, PaintedOn painted_on, SkinCanvas& canvas) {
    NSNumber* bytes = nil;
    [file getResourceValue:&bytes forKey:NSURLFileSizeKey error:nil];
    if (bytes.unsignedLongLongValue > things::ImportLimits::kSkinPictureBytes) {
        return {nil, "This file is too large. " + std::to_string(things::ImportLimits::kSkinPictureBytes >> 20U) +
                        " MB are the most. Save it as 2048 x 2048."};
    }
    NSData* data = [NSData dataWithContentsOfURL:file];
    if (data == nil) {
        return {nil, "This file cannot be opened."};
    }
    if (auto problem = problem_of(data); !problem.empty()) {
        return {nil, std::move(problem)};
    }
    const bool is_own = painted_on == PaintedOn::Template;
    // The template shows a face twice as large, so finer pictures of MakeHuman still help it.
    auto pixels = ModelPicture::unpack({static_cast<const std::byte*>(data.bytes), data.length}, true,
                                       is_own ? kFineSide : 2 * kFineSide);
    if (pixels.points.empty()) {
        return {nil, kSaveAsPng};
    }
    ModelPicture::make_plain(pixels);
    canvas.start(pixels.width);
    canvas.draw_plain(texture_of(canvas.device(), pixels));
    id<MTLTexture> chosen = canvas.finish();
    canvas.start(pixels.width > kSide ? kFineSide : kSide);
    constexpr SkinTemplate::Area kWhole{0, 0, 1, 1};
    canvas.draw(chosen, is_own ? SkinTemplate::between(kWhole, kWhole, kWhole) : SkinTemplate::from_skin());
    return {canvas.finish(), ""};
}

NSData* SkinPicture::png(const scan::Pixels& pixels) {
    constexpr std::size_t kPointBytes = 4;
    NSData* bytes = [NSData dataWithBytes:pixels.points.data() length:pixels.points.size() * kPointBytes];
    const auto provider = CGDataProviderCreateWithCFData((__bridge CFDataRef)bytes);
    const auto space = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    const auto image = CGImageCreate(pixels.width, pixels.height, 8, 32, pixels.width * kPointBytes, space,
                                     static_cast<CGBitmapInfo>(kCGImageAlphaLast) | kCGBitmapByteOrder32Big,
                                     provider, nullptr, false, kCGRenderingIntentDefault);
    NSMutableData* file = [NSMutableData data];
    const auto destination =
        CGImageDestinationCreateWithData((__bridge CFMutableDataRef)file, CFSTR("public.png"), 1, nullptr);
    CGImageDestinationAddImage(destination, image, nullptr);
    const bool is_written = CGImageDestinationFinalize(destination);
    CFRelease(destination);
    CGImageRelease(image);
    CGColorSpaceRelease(space);
    CGDataProviderRelease(provider);
    return is_written ? file : nil;
}

}  // namespace vw::client
