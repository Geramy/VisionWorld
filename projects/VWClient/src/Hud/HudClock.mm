#include <VWClient/Hud/HudClock.hpp>

#include <VWClient/Sign/SignPainter.hpp>

#import <UIKit/UIKit.h>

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
    NSString* text = [NSDateFormatter localizedStringFromDate:time
                                                    dateStyle:NSDateFormatterNoStyle
                                                    timeStyle:NSDateFormatterShortStyle];
    NSDictionary* style = @{
        NSFontAttributeName : [UIFont monospacedDigitSystemFontOfSize:kFontSize
                                                               weight:UIFontWeightSemibold],
        NSForegroundColorAttributeName : UIColor.whiteColor,
    };
    const auto letters = [text sizeWithAttributes:style];
    const CGRect plate{CGPointZero, {std::ceil(letters.width + 2 * kMargin.width),
                                     std::ceil(letters.height + 2 * kMargin.height)}};

    UIGraphicsImageRendererFormat* format = [UIGraphicsImageRendererFormat preferredFormat];
    format.scale = kPixelsPerPoint;
    UIGraphicsImageRenderer* renderer =
        [[UIGraphicsImageRenderer alloc] initWithSize:plate.size format:format];
    UIImage* image = [renderer imageWithActions:^(UIGraphicsImageRendererContext*) {
        [[UIColor colorWithWhite:0 alpha:0.5] setFill];
        [[UIBezierPath bezierPathWithRoundedRect:plate cornerRadius:plate.size.height / 2] fill];
        [text drawAtPoint:CGPointMake(kMargin.width, kMargin.height) withAttributes:style];
    }];
    return SignPainter::paint(image.CGImage,
                              static_cast<float>(plate.size.width) * kMetresPerPoint);
}

}  // namespace

HudClock::HudClock() : painting_(dispatch_queue_create("clock", DISPATCH_QUEUE_SERIAL)) {
    [NSUserDefaults.standardUserDefaults registerDefaults:@{kSetting : @NO}];
}

void HudClock::update() {
    constexpr std::time_t kMinute = 60;
    const bool is_wanted = [NSUserDefaults.standardUserDefaults boolForKey:kSetting];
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
