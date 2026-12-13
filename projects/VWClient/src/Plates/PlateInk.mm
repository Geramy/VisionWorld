#include <VWClient/Plates/PlateInk.hpp>

#include <VWClientCore/Names/NameShelf.hpp>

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
/// Puts the middle of the small letters in the middle of a plate with one line.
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

struct Line {
    /// A CTLine.
    id letters;
    /// Without the space at the end, where the text was broken.
    double width;

    explicit Line(CTLineRef line)
        : letters((__bridge_transfer id)line),
          width(CTLineGetTypographicBounds(line, nullptr, nullptr, nullptr) -
                CTLineGetTrailingWhitespaceWidth(line)) {}
};

/// Breaks the text between words. What does not fit on the last line ends in dots.
std::vector<Line> broken(NSString* text, double width, std::size_t most_lines) {
    std::vector<Line> lines;
    const auto typesetter =
        CTTypesetterCreateWithAttributedString((__bridge CFAttributedStringRef)styled(text));
    const auto length = static_cast<CFIndex>(text.length);
    CFIndex start = 0;
    while (lines.size() + 1 < most_lines) {
        const auto count = CTTypesetterSuggestLineBreak(typesetter, start, width);
        if (start + count >= length) {
            break;
        }
        lines.emplace_back(CTTypesetterCreateLine(typesetter, {start, count}));
        start += count;
    }
    CFRelease(typesetter);
    NSString* rest = [text substringFromIndex:static_cast<NSUInteger>(start)];
    lines.emplace_back(make_line(rest, width));
    return lines;
}

/// Returns how much of the paper is used.
simd_float2 write(const std::string& text, const Paper& paper, id<MTLTexture> pictures,
                  std::size_t picture) {
    // Nil when the bytes are not proper text.
    NSString* const proper = [NSString stringWithUTF8String:text.c_str()];
    NSString* const in_one = [proper stringByReplacingOccurrencesOfString:@"\n" withString:@" "];
    const auto full_width = static_cast<double>(paper.width);
    const auto full_height = static_cast<double>(paper.height());
    const auto lines =
        broken(in_one != nil ? in_one : @"?", full_width - 2 * kMarginAtEnds, paper.most_lines);
    const auto widest = std::ranges::max_element(lines, {}, &Line::width)->width;
    const auto used_width = std::min(widest + 2 * kMarginAtEnds, full_width);
    const auto used_height = static_cast<double>(Paper::height_of(lines.size()));
    const auto top_baseline = (full_height + used_height) / 2 - Paper::kLineHeight + kBaseline;

    const auto gray = CGColorSpaceCreateDeviceGray();
    for (std::size_t size = 0; size < kSizes; ++size) {
        const auto width = paper.width >> size;
        const auto height = paper.height() >> size;
        std::vector<std::uint8_t> pixels(width * height);
        const auto context = CGBitmapContextCreate(pixels.data(), width, height, 8, width, gray,
                                                   static_cast<CGBitmapInfo>(kCGImageAlphaNone));
        const auto scale = 1.0 / static_cast<double>(std::size_t{1} << size);
        CGContextScaleCTM(context, scale, scale);
        auto baseline = top_baseline;
        for (const auto& line : lines) {
            CGContextSetTextPosition(context, (full_width - line.width) / 2, baseline);
            CTLineDraw((__bridge CTLineRef)line.letters, context);
            baseline -= Paper::kLinePitch;
        }
        CGContextRelease(context);
        [pictures replaceRegion:MTLRegionMake2D(0, 0, width, height)
                     mipmapLevel:size
                           slice:picture
                       withBytes:pixels.data()
                     bytesPerRow:width
                   bytesPerImage:0];
    }
    CGColorSpaceRelease(gray);
    return {static_cast<float>(used_width / full_width), static_cast<float>(used_height / full_height)};
}

id<MTLTexture> make_pictures(id<MTLDevice> device, const Paper& paper, std::size_t count) {
    MTLTextureDescriptor* descriptor = [MTLTextureDescriptor new];
    descriptor.textureType = MTLTextureType2DArray;
    descriptor.pixelFormat = MTLPixelFormatR8Unorm;
    descriptor.width = paper.width;
    descriptor.height = paper.height();
    descriptor.arrayLength = count;
    descriptor.mipmapLevelCount = kSizes;
    descriptor.usage = MTLTextureUsageShaderRead;
    descriptor.storageMode = MTLStorageModeShared;
    id<MTLTexture> pictures = [device newTextureWithDescriptor:descriptor];
    pictures.label = @"Plates";
    return pictures;
}

void copy(id<MTLTexture> from, id<MTLTexture> to) {
    std::vector<std::uint8_t> pixels(from.width * from.height);
    for (NSUInteger picture = 0; picture < from.arrayLength; ++picture) {
        for (NSUInteger size = 0; size < kSizes; ++size) {
            const auto width = from.width >> size;
            const auto whole = MTLRegionMake2D(0, 0, width, from.height >> size);
            [from getBytes:pixels.data() bytesPerRow:width bytesPerImage:0 fromRegion:whole mipmapLevel:size slice:picture];
            [to replaceRegion:whole mipmapLevel:size slice:picture withBytes:pixels.data() bytesPerRow:width bytesPerImage:0];
        }
    }
}

}  // namespace

PlateInk::PlateInk(id<MTLDevice> device, Paper paper, std::size_t count)
    : device_(device),
      paper_(paper),
      progress_(std::make_shared<Progress>()),
      queue_(dispatch_queue_create(
          "plates", dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL,
                                                            QOS_CLASS_USER_INITIATED, 0))) {
    progress_->pictures.resize(count);
}

void PlateInk::start(const std::string& text, std::size_t picture) {
    const std::scoped_lock lock{progress_->mutex};
    auto& waiting = progress_->pictures[picture];
    waiting.used.reset();
    const auto number = ++waiting.text;
    dispatch_async(queue_, [=, device = device_, paper = paper_, progress = progress_] {
        @autoreleasepool {
            id<MTLTexture> const before = progress->paper;
            auto pictures = before;
            if (picture >= before.arrayLength) {
                pictures = make_pictures(device, paper, NameShelf::room_for(picture, progress->pictures.size()));
                copy(before, pictures);
            }
            const auto used = write(text, paper, pictures, picture);
            const std::scoped_lock done{progress->mutex};
            progress->paper = pictures;
            auto& written = progress->pictures[picture];
            if (written.text == number) {
                written.used = used;
            }
        }
    });
}

id<MTLTexture> PlateInk::pictures() const {
    const std::scoped_lock lock{progress_->mutex};
    return progress_->paper;
}

std::optional<simd_float2> PlateInk::used(std::size_t picture) const {
    const std::scoped_lock lock{progress_->mutex};
    return progress_->pictures[picture].used;
}

}  // namespace vw::client
