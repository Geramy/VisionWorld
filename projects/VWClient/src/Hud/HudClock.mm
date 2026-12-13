#include <VWClient/Hud/HudClock.hpp>

#include <VWClient/App/WatchedSetting.hpp>
#include <VWClient/Hud/Brush.hpp>
#include <VWClient/Sign/SignPainter.hpp>

#import <Foundation/Foundation.h>

#include <cmath>
#include <utility>

namespace vw::client {
namespace {

NSString* const kSetting = @"ShowClock";

/// So that text is as large as in a window at the same distance, like the trouble sign.
constexpr float kMetresPerPoint = 1.5F / 1360;
constexpr CGFloat kPixelsPerPoint = 2;
constexpr CGFloat kFontSize = 30;
constexpr CGSize kMargin{22, 10};

std::shared_ptr<const SignPicture> paint(NSDate* time) {
    constexpr TextLook kLook{.size = kFontSize, .weight = Weight::Semibold, .has_even_digits = true};
    NSString* text = [NSDateFormatter localizedStringFromDate:time
                                                    dateStyle:NSDateFormatterNoStyle
                                                    timeStyle:NSDateFormatterShortStyle];
    const auto letters = Brush::size_of(text, kLook);
    const CGRect plate{CGPointZero, {std::ceil(letters.width + 2 * kMargin.width),
                                     std::ceil(letters.height + 2 * kMargin.height)}};
    const auto colors = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    const auto context = CGBitmapContextCreate(
        nullptr, static_cast<std::size_t>(plate.size.width * kPixelsPerPoint),
        static_cast<std::size_t>(plate.size.height * kPixelsPerPoint), 8, 0, colors,
        static_cast<CGBitmapInfo>(kCGImageAlphaPremultipliedLast));
    CGContextTranslateCTM(context, 0, plate.size.height * kPixelsPerPoint);
    CGContextScaleCTM(context, kPixelsPerPoint, -kPixelsPerPoint);
    fill_pill(context, plate, 0, 0, 0, 0.5);
    {
        Brush brush{context};
        brush.write(text, kLook, {kMargin.width, kMargin.height});
    }
    const auto image = CGBitmapContextCreateImage(context);
    auto picture = SignPainter::paint(image, static_cast<float>(plate.size.width) * kMetresPerPoint);
    CGImageRelease(image);
    CGContextRelease(context);
    CGColorSpaceRelease(colors);
    return picture;
}

}  // namespace

HudClock::HudClock() : painting_(dispatch_queue_create("clock", DISPATCH_QUEUE_SERIAL)) {
    [NSUserDefaults.standardUserDefaults registerDefaults:@{kSetting : @NO}];
}

void HudClock::update() {
    constexpr std::time_t kMinute = 60;
    const auto is_wanted =
        WatchedSetting::now<[]() -> bool { return [NSUserDefaults.standardUserDefaults boolForKey:kSetting]; }>();
    const auto minute = is_wanted ? std::time(nullptr) / kMinute : 0;
    if (std::exchange(minute_, minute) == minute) {
        return;
    }
    const auto news = news_;
    dispatch_async(painting_, ^{
        news->publish(is_wanted ? paint(NSDate.date) : nullptr);
    });
}

}  // namespace vw::client
