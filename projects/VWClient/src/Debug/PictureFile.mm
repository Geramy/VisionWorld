#include <VWClient/Debug/PictureFile.hpp>

#import <CoreGraphics/CoreGraphics.h>
#import <ImageIO/ImageIO.h>

namespace vw::client {

void PictureFile::write(const std::vector<Pixel>& pixels, NSUInteger width, NSUInteger height,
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

}  // namespace vw::client
