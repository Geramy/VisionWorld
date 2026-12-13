#include <VWClient/Hud/ButtonPictures.hpp>

#include <VWClient/Sign/PictureUpload.hpp>
#include <VWClientCore/Menu/SideButtons.hpp>

#import <UIKit/UIKit.h>

#include <algorithm>

namespace vw::client {
namespace {

constexpr std::size_t kBytes = 4;
/// The system rounds sizes to whole points, so everything is drawn large and scaled down.
constexpr CGFloat kPoints = 100;

NSString* text_of(std::string_view words) {
    return [[NSString alloc] initWithBytes:words.data()
                                    length:words.size()
                                  encoding:NSUTF8StringEncoding];
}

void draw_scaled(CGContextRef context, CGPoint middle, CGFloat scale, void (^draw)()) {
    CGContextSaveGState(context);
    CGContextTranslateCTM(context, middle.x, middle.y);
    CGContextScaleCTM(context, scale, scale);
    draw();
    CGContextRestoreGState(context);
}

/// All lengths are in radii of the button, and y points down.
void paint_symbol(CGContextRef context, std::string_view name) {
    constexpr CGFloat kSize = 1.0;
    constexpr CGFloat kWidest = 1.3;
    UIImageSymbolConfiguration* style =
        [UIImageSymbolConfiguration configurationWithPointSize:kPoints weight:UIImageSymbolWeightBold];
    UIImage* symbol = [[UIImage systemImageNamed:text_of(name) withConfiguration:style]
        imageWithTintColor:[UIColor colorWithWhite:0.98 alpha:1]
             renderingMode:UIImageRenderingModeAlwaysOriginal];
    draw_scaled(context, CGPointZero, std::min(kSize / kPoints, kWidest / symbol.size.width), ^{
        [symbol drawAtPoint:{-symbol.size.width / 2, -symbol.size.height / 2}];
    });
}

void paint_count(CGContextRef context, std::uint32_t count) {
    constexpr CGFloat kHalfHeight = 0.5;
    constexpr CGPoint kMiddle{0.86, -0.86};
    constexpr CGFloat kSize = 0.72;
    NSString* text = count > 99 ? @"99+" : @(count).stringValue;
    NSDictionary* style = @{
        NSFontAttributeName : [UIFont systemFontOfSize:kPoints weight:UIFontWeightBold],
        NSForegroundColorAttributeName : UIColor.whiteColor,
    };
    const auto letters = [text sizeWithAttributes:style];
    const auto half_width = std::max(kHalfHeight, letters.width * kSize / kPoints / 2 + 0.2);
    // Long numbers grow to the left, where there is room.
    const auto middle = std::min(kMiddle.x, ButtonPictures::kHalfSide - half_width - 0.04);
    const CGRect dot{{middle - half_width, kMiddle.y - kHalfHeight}, {2 * half_width, 2 * kHalfHeight}};
    [[UIColor colorWithRed:0.93 green:0.16 blue:0.18 alpha:1] setFill];
    [[UIBezierPath bezierPathWithRoundedRect:dot cornerRadius:kHalfHeight] fill];
    draw_scaled(context, {middle, kMiddle.y}, kSize / kPoints, ^{
        [text drawAtPoint:{-letters.width / 2, -letters.height / 2} withAttributes:style];
    });
}

void paint(CGContextRef context, CGFloat side, const ButtonLook& button) {
    const auto radius = side / 2 / ButtonPictures::kHalfSide;
    CGContextTranslateCTM(context, side / 2, side / 2);
    CGContextScaleCTM(context, radius, -radius);
    UIGraphicsPushContext(context);
    paint_symbol(context, SideButtons::kAll[button.number].symbol);
    if (button.count > 0) {
        paint_count(context, button.count);
    }
    UIGraphicsPopContext();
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

auto ButtonPictures::paint(const std::vector<ButtonLook>& buttons) -> std::shared_ptr<const Painted> {
    auto painted = std::make_shared<Painted>();
    painted->count = buttons.size();
    auto& pixels = painted->pixels;
    const auto colors = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    for (const auto& button : buttons) {
        for (std::size_t size = 0; size < kSizes; ++size) {
            const auto side = kPixels >> size;
            const auto begin = pixels.size();
            pixels.resize(begin + side * side * kBytes);
            const auto context = CGBitmapContextCreate(
                pixels.data() + begin, side, side, 8, side * kBytes, colors,
                static_cast<CGBitmapInfo>(kCGImageAlphaPremultipliedLast));
            CGContextSetInterpolationQuality(context, kCGInterpolationHigh);
            vw::client::paint(context, static_cast<CGFloat>(side), button);
            CGContextRelease(context);
        }
    }
    CGColorSpaceRelease(colors);
    return painted;
}

void ButtonPictures::load(const Painted& painted) {
    painted_ = painted.count;
    texture_ = PictureUpload::layers(device_, painted.count, kPixels, kSizes, painted.pixels.data());
}

}  // namespace vw::client
