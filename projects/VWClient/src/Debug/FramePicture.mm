#include <VWClient/Debug/FramePicture.hpp>

#include <VWClient/Debug/StartupLog.hpp>

#import <CoreGraphics/CoreGraphics.h>
#import <ImageIO/ImageIO.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace vw::client {
namespace {

/// Blue, green, red and an unused byte, as the drawable stores it.
using Pixel = std::uint32_t;
constexpr Pixel kRed = 0xFFFF0000;

/// Full size would be slow to send and no clearer.
constexpr NSUInteger kPictureScale = 2;

Pixel shade_of(float depth) {
    if (!(depth > 0.0F)) {
        return kRed;
    }
    // Even steps for even ratios, from 1 near to a millionth far away.
    const auto level = std::clamp(1.0F + std::log10(depth) / 6.0F, 0.0F, 1.0F);
    const auto gray = static_cast<Pixel>(level * 255.0F);
    return 0xFF000000 | gray << 16 | gray << 8 | gray;
}

template <typename T>
T value_at(const FramePicture& picture, id<MTLBuffer> buffer, NSUInteger x, NSUInteger y) {
    T value;
    std::memcpy(&value,
                static_cast<const std::byte*>(buffer.contents) + y * picture.row_bytes + x * 4,
                sizeof(value));
    return value;
}

void log_contents(const FramePicture& picture, NSString* name) {
    std::size_t empty = 0;
    std::size_t invalid = 0;
    std::size_t black = 0;
    double blue = 0;
    double green = 0;
    double red = 0;
    auto nearest = 0.0F;
    auto farthest = 1.0F;
    for (NSUInteger y = 0; y < picture.height; ++y) {
        for (NSUInteger x = 0; x < picture.width; ++x) {
            const auto depth = value_at<float>(picture, picture.depth, x, y);
            const auto color = value_at<Pixel>(picture, picture.color, x, y);
            black += (color & 0xFFFFFF) == 0 ? 1 : 0;
            if (std::isnan(depth)) {
                ++invalid;
            } else if (depth == 0.0F) {
                ++empty;
                blue += color & 0xFF;
                green += color >> 8 & 0xFF;
                red += color >> 16 & 0xFF;
            } else {
                nearest = std::max(nearest, depth);
                farthest = std::min(farthest, depth);
            }
        }
    }
    const auto pixel_count = static_cast<double>(picture.width * picture.height);
    const auto percent = [&](std::size_t count) {
        return 100.0 * static_cast<double>(count) / pixel_count;
    };
    const auto mean = 1.0 / static_cast<double>(std::max<std::size_t>(empty, 1));
    // tools/headset/check_drawing.py reads the first number.
    NSString* contents = [NSString
        stringWithFormat:@"%@: no valid depth in %zu of %lux%lu pixels, depth 0 with mean colour "
                         @"(%.0f, %.0f, %.0f), black in %.1f%%, other depths %g to %g",
                         name, empty + invalid, picture.width, picture.height, red * mean,
                         green * mean, blue * mean, percent(black), farthest, nearest];
    NSLog(@"%@", contents);
    StartupLog::write(contents.UTF8String);
}

void write_png(const std::vector<Pixel>& pixels, NSUInteger width, NSUInteger height,
               NSString* name) {
    NSURL* folder = [NSFileManager.defaultManager URLsForDirectory:NSDocumentDirectory
                                                         inDomains:NSUserDomainMask]
                        .firstObject;
    NSURL* file = [folder URLByAppendingPathComponent:[name stringByAppendingString:@".png"]];
    NSData* bytes = [NSData dataWithBytes:pixels.data() length:pixels.size() * sizeof(Pixel)];

    const auto provider = CGDataProviderCreateWithCFData((__bridge CFDataRef)bytes);
    const auto space = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    const auto image = CGImageCreate(width, height, 8, 32, width * sizeof(Pixel), space,
                                     static_cast<CGBitmapInfo>(kCGImageAlphaNoneSkipFirst) |
                                         kCGBitmapByteOrder32Little,
                                     provider, nullptr, false, kCGRenderingIntentDefault);
    const auto destination =
        CGImageDestinationCreateWithURL((__bridge CFURLRef)file, CFSTR("public.png"), 1, nullptr);
    if (destination != nullptr) {
        CGImageDestinationAddImage(destination, image, nullptr);
        const bool written = CGImageDestinationFinalize(destination);
        NSLog(@"%@ %@", written ? @"Saved" : @"Could not save", file.path);
        CFRelease(destination);
    }
    CGImageRelease(image);
    CGColorSpaceRelease(space);
    CGDataProviderRelease(provider);
}

/// Far apart for the small numbers that follow each other.
Pixel shade_of_area(std::uint32_t number) {
    return 0xFF000000 | (number * 0x3B5F97 & 0xFFFFFF);
}

void write_drawn(const FramePicture& picture, NSString* name) {
    std::vector<Pixel> colors;
    for (NSUInteger y = 0; y < picture.height; ++y) {
        for (NSUInteger x = 0; x < picture.width; ++x) {
            colors.push_back(value_at<Pixel>(picture, picture.color, x, y));
        }
    }
    write_png(colors, picture.width, picture.height, [name stringByAppendingString:@"-drawn"]);
}

void write_gaze(const FramePicture& picture, NSString* name) {
    std::vector<Pixel> shades;
    for (NSUInteger y = 0; y < picture.height; ++y) {
        for (NSUInteger x = 0; x < picture.width; ++x) {
            std::uint32_t number = 0;
            std::memcpy(&number,
                        static_cast<const std::byte*>(picture.gaze.contents) +
                            y * picture.gaze_row_bytes + x * picture.gaze_pixel_bytes,
                        picture.gaze_pixel_bytes);
            shades.push_back(shade_of_area(number));
        }
    }
    write_png(shades, picture.width, picture.height, [name stringByAppendingString:@"-gaze"]);
}

/// Where to read each picture column and row, undoing the uneven pixel sizes.
struct Unwarp {
    explicit Unwarp(const FramePicture& picture) {
        const auto screen = picture.rates != nil
                                ? picture.rates.screenSize
                                : MTLSizeMake(picture.width, picture.height, 1);
        const auto source = [&](NSUInteger x, NSUInteger y) {
            const MTLCoordinate2D at{static_cast<float>(x), static_cast<float>(y)};
            return picture.rates != nil
                       ? [picture.rates mapScreenToPhysicalCoordinates:at
                                                              forLayer:picture.rate_layer]
                       : at;
        };
        for (NSUInteger x = 0; x < screen.width; x += kPictureScale) {
            columns.push_back(std::min(static_cast<NSUInteger>(source(x, 0).x), picture.width - 1));
        }
        for (NSUInteger y = 0; y < screen.height; y += kPictureScale) {
            rows.push_back(std::min(static_cast<NSUInteger>(source(0, y).y), picture.height - 1));
        }
    }

    std::vector<NSUInteger> columns;
    std::vector<NSUInteger> rows;
};

}  // namespace

void FramePicture::save(NSString* name) const {
    log_contents(*this, name);

    const Unwarp unwarp{*this};
    std::vector<Pixel> colors;
    std::vector<Pixel> depths;
    for (const auto y : unwarp.rows) {
        for (const auto x : unwarp.columns) {
            colors.push_back(value_at<Pixel>(*this, color, x, y));
            depths.push_back(shade_of(value_at<float>(*this, depth, x, y)));
        }
    }
    write_png(colors, unwarp.columns.size(), unwarp.rows.size(),
              [name stringByAppendingString:@"-color"]);
    write_png(depths, unwarp.columns.size(), unwarp.rows.size(),
              [name stringByAppendingString:@"-depth"]);
    if (rates != nil) {
        write_drawn(*this, name);
    }
    if (gaze != nil) {
        write_gaze(*this, name);
    }
}

}  // namespace vw::client
