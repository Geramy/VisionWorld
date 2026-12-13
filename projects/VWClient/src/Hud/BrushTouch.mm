#include <VWClient/Hud/Brush.hpp>

#include <TargetConditionals.h>

#if !TARGET_OS_OSX

#import <UIKit/UIKit.h>

#include <algorithm>

namespace vw::client {
namespace {

UIFontWeight weight_of(Weight weight) {
    return weight == Weight::Medium     ? UIFontWeightMedium
           : weight == Weight::Semibold ? UIFontWeightSemibold
                                        : UIFontWeightBold;
}

NSDictionary* style_of(const TextLook& look) {
    const auto weight = weight_of(look.weight);
    return @{
        NSFontAttributeName : look.has_even_digits
            ? [UIFont monospacedDigitSystemFontOfSize:look.size weight:weight]
            : [UIFont systemFontOfSize:look.size weight:weight],
        NSForegroundColorAttributeName : UIColor.whiteColor,
    };
}

}  // namespace

Brush::Brush(CGContextRef context) : context_(context) {
    UIGraphicsPushContext(context_);
}

Brush::~Brush() {
    UIGraphicsPopContext();
}

CGSize Brush::size_of(NSString* text, const TextLook& look) {
    return [text sizeWithAttributes:style_of(look)];
}

void Brush::write(NSString* text, const TextLook& look, CGPoint corner) {
    [text drawAtPoint:corner withAttributes:style_of(look)];
}

void Brush::draw_symbol(NSString* name, CGPoint middle, CGFloat size, CGFloat widest) {
    UIImageSymbolConfiguration* style =
        [UIImageSymbolConfiguration configurationWithPointSize:100 weight:UIImageSymbolWeightBold];
    UIImage* symbol = [[UIImage systemImageNamed:name withConfiguration:style]
        imageWithTintColor:[UIColor colorWithWhite:0.98 alpha:1]
             renderingMode:UIImageRenderingModeAlwaysOriginal];
    const auto scale = std::min(size / 100, widest / symbol.size.width);
    // UIKit paints it with as many pixels as it has points, so it keeps its own size.
    CGContextSaveGState(context_);
    CGContextTranslateCTM(context_, middle.x, middle.y);
    CGContextScaleCTM(context_, scale, scale);
    [symbol drawAtPoint:{-symbol.size.width / 2, -symbol.size.height / 2}];
    CGContextRestoreGState(context_);
}

}  // namespace vw::client

#endif
