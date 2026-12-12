#include <VWClient/Names/NameInk.hpp>

#import <CoreGraphics/CoreGraphics.h>
#import <CoreText/CoreText.h>
#import <Foundation/Foundation.h>

#include <algorithm>
#include <cstdint>
#include <vector>

namespace vw::client {
namespace {

constexpr std::size_t kSizes = 5;
constexpr CGFloat kFontSize = 60;
constexpr CGFloat kMarginAtEnds = 34;
/// Puts the middle of the small letters in the middle of the plate.
constexpr CGFloat kBaseline = 29;

NSAttributedString* styled(NSString* text) {
    const auto font = CTFontCreateUIFontForLanguage(kCTFontUIFontEmphasizedSystem, kFontSize, nullptr);
    const auto white = CGColorCreateGenericGray(1, 1);
    NSDictionary* style = @{
        (__bridge NSString*)kCTFontAttributeName : (__bridge_transfer id)font,
        (__bridge NSString*)kCTForegroundColorAttributeName : (__bridge_transfer id)white,
    };
    return [[NSAttributedString alloc] initWithString:text attributes:style];
}

CTLineRef make_line(NSString* text, double most) {
    const auto line = CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)styled(text));
    if (CTLineGetTypographicBounds(line, nullptr, nullptr, nullptr) <= most) {
        return line;
    }
    const auto dots = CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)styled(@"…"));
    const auto cut = CTLineCreateTruncatedLine(line, most, kCTLineTruncationEnd, dots);
    CFRelease(dots);
    if (cut == nullptr) {
        return line;
    }
    CFRelease(line);
    return cut;
}

}  // namespace

NameInk::NameInk(id<MTLDevice> device, std::size_t count) {
    MTLTextureDescriptor* descriptor = [MTLTextureDescriptor new];
    descriptor.textureType = MTLTextureType2DArray;
    descriptor.pixelFormat = MTLPixelFormatR8Unorm;
    descriptor.width = kWidth;
    descriptor.height = kHeight;
    descriptor.arrayLength = count;
    descriptor.mipmapLevelCount = kSizes;
    descriptor.usage = MTLTextureUsageShaderRead;
    descriptor.storageMode = MTLStorageModeShared;
    pictures_ = [device newTextureWithDescriptor:descriptor];
    pictures_.label = @"Names";
}

float NameInk::write(const std::string& name, std::size_t picture) {
    // Nil when the bytes are not proper text.
    NSString* text = [NSString stringWithUTF8String:name.c_str()];
    const auto line = make_line(text != nil ? text : @"?", kWidth - 2 * kMarginAtEnds);
    const auto used = std::min(
        CTLineGetTypographicBounds(line, nullptr, nullptr, nullptr) + 2 * kMarginAtEnds, double{kWidth});

    const auto gray = CGColorSpaceCreateDeviceGray();
    for (std::size_t size = 0; size < kSizes; ++size) {
        const auto width = kWidth >> size;
        const auto height = kHeight >> size;
        std::vector<std::uint8_t> pixels(width * height);
        const auto context = CGBitmapContextCreate(pixels.data(), width, height, 8, width, gray,
                                                   static_cast<CGBitmapInfo>(kCGImageAlphaNone));
        const auto scale = 1.0 / static_cast<double>(std::size_t{1} << size);
        CGContextScaleCTM(context, scale, scale);
        CGContextSetTextPosition(context, (kWidth - used) / 2 + kMarginAtEnds, kBaseline);
        CTLineDraw(line, context);
        CGContextRelease(context);
        [pictures_ replaceRegion:MTLRegionMake2D(0, 0, width, height)
                     mipmapLevel:size
                           slice:picture
                       withBytes:pixels.data()
                     bytesPerRow:width
                   bytesPerImage:0];
    }
    CGColorSpaceRelease(gray);
    CFRelease(line);
    return static_cast<float>(used / kWidth);
}

}  // namespace vw::client
