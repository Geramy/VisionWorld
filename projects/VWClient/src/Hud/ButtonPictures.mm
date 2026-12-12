#include <VWClient/Hud/ButtonPictures.hpp>

#include <VWClientCore/Menu/SideButtons.hpp>

#import <UIKit/UIKit.h>

#include <algorithm>

namespace vw::client {
namespace {

constexpr std::size_t kBytes = 4;

NSString* text_of(std::string_view words) {
    return [[NSString alloc] initWithBytes:words.data()
                                    length:words.size()
                                  encoding:NSUTF8StringEncoding];
}

/// All lengths are in radii of the button, and y points down.
void paint_symbol(std::string_view name) {
    constexpr CGFloat kFontSize = 0.82;
    constexpr CGFloat kWidest = 1.15;
    UIImageSymbolConfiguration* style =
        [UIImageSymbolConfiguration configurationWithPointSize:100 weight:UIImageSymbolWeightMedium];
    UIImage* symbol = [[UIImage systemImageNamed:text_of(name) withConfiguration:style]
        imageWithTintColor:[UIColor colorWithWhite:0.98 alpha:1]
             renderingMode:UIImageRenderingModeAlwaysOriginal];
    const auto scale = std::min(kFontSize / 100, kWidest / symbol.size.width);
    const CGSize size{symbol.size.width * scale, symbol.size.height * scale};
    [symbol drawInRect:{{-size.width / 2, -size.height / 2}, size}];
}

void paint_count(std::uint32_t count) {
    constexpr CGFloat kHalfHeight = 0.36;
    constexpr CGPoint kMiddle{0.78, -0.78};
    NSString* text = count > 99 ? @"99+" : @(count).stringValue;
    NSDictionary* style = @{
        NSFontAttributeName : [UIFont systemFontOfSize:0.5 weight:UIFontWeightBold],
        NSForegroundColorAttributeName : UIColor.whiteColor,
    };
    const auto letters = [text sizeWithAttributes:style];
    const auto half_width = std::max(kHalfHeight, letters.width / 2 + 0.14);
    // Long numbers grow to the left, where there is room.
    const auto middle = std::min(kMiddle.x, ButtonPictures::kHalfSide - half_width - 0.04);
    const CGRect dot{{middle - half_width, kMiddle.y - kHalfHeight}, {2 * half_width, 2 * kHalfHeight}};
    [[UIColor colorWithRed:0.93 green:0.16 blue:0.18 alpha:1] setFill];
    [[UIBezierPath bezierPathWithRoundedRect:dot cornerRadius:kHalfHeight] fill];
    [text drawAtPoint:{middle - letters.width / 2, kMiddle.y - letters.height / 2} withAttributes:style];
}

}  // namespace

ButtonPictures::ButtonPictures(id<MTLDevice> device)
    : device_(device),
      painting_(dispatch_queue_create("Side buttons", DISPATCH_QUEUE_SERIAL)) {}

void ButtonPictures::update(std::span<const ButtonLook> buttons) {
    if (const auto* news = news_->take()) {
        load(**news);
    }
    if (std::ranges::equal(buttons, counts_, {}, &ButtonLook::count)) {
        return;
    }
    counts_.clear();
    std::ranges::transform(buttons, std::back_inserter(counts_), &ButtonLook::count);
    const std::vector wanted(buttons.begin(), buttons.end());
    const auto news = news_;
    dispatch_async(painting_, ^{
        news->publish(paint(wanted));
    });
}

auto ButtonPictures::paint(const std::vector<ButtonLook>& buttons) -> std::shared_ptr<const Pixels> {
    constexpr auto kPictureBytes = kPixels * kPixels * kBytes;
    auto pixels = std::make_shared<Pixels>(buttons.size() * kPictureBytes);
    const auto colors = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    for (std::size_t i = 0; i < buttons.size(); ++i) {
        const auto context = CGBitmapContextCreate(
            pixels->data() + i * kPictureBytes, kPixels, kPixels, 8, kPixels * kBytes, colors,
            static_cast<CGBitmapInfo>(kCGImageAlphaPremultipliedLast));
        constexpr auto kRadius = static_cast<CGFloat>(kPixels) / 2 / kHalfSide;
        CGContextTranslateCTM(context, kPixels / 2.0, kPixels / 2.0);
        CGContextScaleCTM(context, kRadius, -kRadius);
        UIGraphicsPushContext(context);
        paint_symbol(SideButtons::kAll[buttons[i].number].symbol);
        if (buttons[i].count > 0) {
            paint_count(buttons[i].count);
        }
        UIGraphicsPopContext();
        CGContextRelease(context);
    }
    CGColorSpaceRelease(colors);
    return pixels;
}

void ButtonPictures::load(const Pixels& pixels) {
    constexpr auto kRow = kPixels * kBytes;
    painted_ = pixels.size() / (kRow * kPixels);
    MTLTextureDescriptor* descriptor =
        [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm_sRGB
                                                           width:kPixels
                                                          height:kPixels
                                                       mipmapped:NO];
    descriptor.textureType = MTLTextureType2DArray;
    descriptor.arrayLength = painted_;
    texture_ = [device_ newTextureWithDescriptor:descriptor];
    for (std::size_t i = 0; i < painted_; ++i) {
        [texture_ replaceRegion:MTLRegionMake2D(0, 0, kPixels, kPixels)
                    mipmapLevel:0
                          slice:i
                      withBytes:pixels.data() + i * kRow * kPixels
                    bytesPerRow:kRow
                  bytesPerImage:kRow * kPixels];
    }
}

}  // namespace vw::client
