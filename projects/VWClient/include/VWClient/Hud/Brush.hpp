#pragma once

#import <CoreGraphics/CoreGraphics.h>
#import <Foundation/Foundation.h>

namespace vw::client {

enum class Weight { Medium, Semibold, Bold };

struct TextLook {
    CGFloat size;
    Weight weight;
    bool has_even_digits = false;
};

/// White text and symbols in a picture whose y points down, on every system. Each has its own
/// file for this.
class Brush {
public:
    /// Nothing else may draw into `context` while this lives.
    explicit Brush(CGContextRef context);
    ~Brush();
    Brush(const Brush&) = delete;
    Brush& operator=(const Brush&) = delete;

    [[nodiscard]] static CGSize size_of(NSString* text, const TextLook& look);
    /// `corner` is the upper left one.
    void write(NSString* text, const TextLook& look, CGPoint corner);

    /// An SF Symbol around `middle`, as large as letters of `size` but at most `widest`.
    void draw_symbol(NSString* name, CGPoint middle, CGFloat size, CGFloat widest);

private:
    CGContextRef context_;
};

/// Fills a rectangle with round ends.
inline void fill_pill(CGContextRef context, CGRect place, CGFloat red, CGFloat green, CGFloat blue,
                      CGFloat alpha) {
    const auto radius = place.size.height / 2;
    const auto outline = CGPathCreateWithRoundedRect(place, radius, radius, nullptr);
    CGContextSetRGBFillColor(context, red, green, blue, alpha);
    CGContextAddPath(context, outline);
    CGContextFillPath(context);
    CGPathRelease(outline);
}

}  // namespace vw::client
