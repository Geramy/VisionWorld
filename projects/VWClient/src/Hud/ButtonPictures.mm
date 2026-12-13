#include <VWClient/Hud/ButtonPictures.hpp>

#include <VWClient/Hud/Brush.hpp>
#include <VWClient/Sign/PictureUpload.hpp>
#include <VWClientCore/Menu/SideButtons.hpp>

#include <algorithm>

namespace vw::client {
namespace {

constexpr std::size_t kBytes = 4;
constexpr std::string_view kArrow = "arrow.left";

NSString* text_of(std::string_view words) {
    return [[NSString alloc] initWithBytes:words.data()
                                    length:words.size()
                                  encoding:NSUTF8StringEncoding];
}

/// All lengths are in radii of the button, and y points down.
void paint_symbol(Brush& brush, std::string_view name) {
    constexpr CGFloat kSize = 1.0;
    constexpr CGFloat kWidest = 1.3;
    brush.draw_symbol(text_of(name), CGPointZero, kSize, kWidest);
}

void paint_name(Brush& brush, CGContextRef context, std::string_view name) {
    constexpr CGFloat kMiddle = 1.5;
    constexpr CGFloat kSize = 0.5;
    constexpr CGFloat kWidest = 2 * SideButtons::kHalfSlotMetres / SideButtons::kRadiusMetres;
    constexpr CGFloat kPoints = 100;
    constexpr TextLook kLook{.size = kPoints, .weight = Weight::Bold};
    NSString* text = text_of(name);
    const auto letters = Brush::size_of(text, kLook);
    const auto scale = std::min(kSize / kPoints, kWidest / std::max(letters.width, 1.0));
    CGContextSaveGState(context);
    CGContextTranslateCTM(context, 0, kMiddle);
    CGContextScaleCTM(context, scale, scale);
    brush.write(text, kLook, {-letters.width / 2, -letters.height / 2});
    CGContextRestoreGState(context);
}

void paint_count(Brush& brush, CGContextRef context, std::uint32_t count) {
    constexpr CGFloat kHalfHeight = 0.5;
    constexpr CGPoint kMiddle{0.86, -0.86};
    constexpr CGFloat kSize = 0.72;
    // The system rounds the size of letters to whole points, so they are measured large.
    constexpr CGFloat kPoints = 100;
    constexpr TextLook kLook{.size = kPoints, .weight = Weight::Bold};
    NSString* text = count > 99 ? @"99+" : @(count).stringValue;
    const auto letters = Brush::size_of(text, kLook);
    const auto scale = kSize / kPoints;
    const auto half_width = std::max(kHalfHeight, letters.width * scale / 2 + 0.2);
    // Long numbers grow to the left, where there is room.
    constexpr CGFloat kRightEnd = 1.41;
    const auto middle = std::min(kMiddle.x, kRightEnd - half_width);
    const CGRect dot{{middle - half_width, kMiddle.y - kHalfHeight}, {2 * half_width, 2 * kHalfHeight}};
    fill_pill(context, dot, 0.93, 0.16, 0.18, 1);
    CGContextSaveGState(context);
    CGContextTranslateCTM(context, middle, kMiddle.y);
    CGContextScaleCTM(context, scale, scale);
    brush.write(text, kLook, {-letters.width / 2, -letters.height / 2});
    CGContextRestoreGState(context);
}

void paint(CGContextRef context, CGFloat side, const ButtonLook& button, bool has_name) {
    const auto radius = side / 2 / ButtonPictures::kHalfSide;
    CGContextTranslateCTM(context, side / 2, side / 2);
    CGContextScaleCTM(context, radius, -radius);
    Brush brush{context};
    paint_symbol(brush, button.symbol);
    if (has_name && !button.title.empty()) {
        paint_name(brush, context, button.title);
    }
    if (button.count > 0) {
        paint_count(brush, context, button.count);
    }
}

}  // namespace

ButtonPictures::ButtonPictures(id<MTLDevice> device)
    : device_(device),
      painting_(dispatch_queue_create("Round buttons", DISPATCH_QUEUE_SERIAL)) {}

void ButtonPictures::update(std::span<const ButtonLook> buttons, bool has_names) {
    if (auto* news = news_->take()) {
        load(**news);
        news->reset();
    }
    if (std::ranges::equal(buttons, counts_, {}, &ButtonLook::count)) {
        return;
    }
    counts_.clear();
    std::ranges::transform(buttons, std::back_inserter(counts_), &ButtonLook::count);
    std::vector wanted(buttons.begin(), buttons.end());
    wanted.push_back({.symbol = kArrow});
    const auto news = news_;
    dispatch_async(painting_, ^{
        news->publish(paint(wanted, has_names));
    });
}

auto ButtonPictures::paint(const std::vector<ButtonLook>& buttons, bool has_names)
    -> std::shared_ptr<const Painted> {
    auto painted = std::make_shared<Painted>();
    painted->count = buttons.size() - 1;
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
            vw::client::paint(context, static_cast<CGFloat>(side), button, has_names);
            CGContextRelease(context);
        }
    }
    CGColorSpaceRelease(colors);
    return painted;
}

void ButtonPictures::load(const Painted& painted) {
    painted_ = painted.count;
    texture_ = PictureUpload::layers(device_, painted.count + 1, kPixels, kSizes, painted.pixels.data());
}

}  // namespace vw::client
