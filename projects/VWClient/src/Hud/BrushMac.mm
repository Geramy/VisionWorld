#include <VWClient/Hud/Brush.hpp>

#include <TargetConditionals.h>

#if TARGET_OS_OSX

#import <AppKit/AppKit.h>

#include <algorithm>

namespace vw::client {
namespace {

NSFontWeight weight_of(Weight weight) {
    return weight == Weight::Medium     ? NSFontWeightMedium
           : weight == Weight::Semibold ? NSFontWeightSemibold
                                        : NSFontWeightBold;
}

NSDictionary* style_of(const TextLook& look) {
    const auto weight = weight_of(look.weight);
    return @{
        NSFontAttributeName : look.has_even_digits
            ? [NSFont monospacedDigitSystemFontOfSize:look.size weight:weight]
            : [NSFont systemFontOfSize:look.size weight:weight],
        NSForegroundColorAttributeName : NSColor.whiteColor,
    };
}

}  // namespace

Brush::Brush(CGContextRef context) : context_(context) {
    [NSGraphicsContext saveGraphicsState];
    NSGraphicsContext.currentContext = [NSGraphicsContext graphicsContextWithCGContext:context_
                                                                               flipped:YES];
}

Brush::~Brush() {
    [NSGraphicsContext restoreGraphicsState];
}

CGSize Brush::size_of(NSString* text, const TextLook& look) {
    return [text sizeWithAttributes:style_of(look)];
}

void Brush::write(NSString* text, const TextLook& look, CGPoint corner) {
    [text drawAtPoint:corner withAttributes:style_of(look)];
}

void Brush::draw_symbol(NSString* name, CGPoint middle, CGFloat size, CGFloat widest) {
    NSImage* symbol = [[NSImage imageWithSystemSymbolName:name accessibilityDescription:nil]
        imageWithSymbolConfiguration:[NSImageSymbolConfiguration
                                         configurationWithPointSize:100
                                                             weight:NSFontWeightBold]];
    if (symbol == nil) {
        return;
    }
    const auto scale = std::min(size / 100, widest / symbol.size.width);
    const CGSize drawn{symbol.size.width * scale, symbol.size.height * scale};
    const CGRect place{{middle.x - drawn.width / 2, middle.y - drawn.height / 2}, drawn};
    // White over what was drawn, as a colour for the symbol itself also fills its holes.
    CGContextSaveGState(context_);
    CGContextBeginTransparencyLayerWithRect(context_, place, nullptr);
    [symbol drawInRect:place
              fromRect:NSZeroRect
             operation:NSCompositingOperationSourceOver
              fraction:1
        respectFlipped:YES
                 hints:nil];
    CGContextSetBlendMode(context_, kCGBlendModeSourceAtop);
    CGContextSetGrayFillColor(context_, 0.98, 1);
    CGContextFillRect(context_, place);
    CGContextEndTransparencyLayer(context_);
    CGContextRestoreGState(context_);
}

}  // namespace vw::client

#endif
