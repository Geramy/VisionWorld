#include <VWScanMaker/Pictures/StereoPhoto.hpp>

#import <ImageIO/ImageIO.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>

#include <cmath>

namespace vw::scan {
namespace {

constexpr double kFilmWidth = 36.0;
constexpr double kPictureQuality = 0.95;

id inside(NSDictionary* from, CFStringRef key, Class kind) {
    const id found = [from isKindOfClass:NSDictionary.class] ? from[(__bridge NSString*)key] : nil;
    return [found isKindOfClass:kind] ? found : nil;
}

NSDictionary* properties(CGImageSourceRef source, std::size_t index) {
    return CFBridgingRelease(CGImageSourceCopyPropertiesAtIndex(source, index, nullptr));
}

/// The group of the file that holds a left and a right picture. Their places are not always 0 and 1.
NSDictionary* stereo_group(CGImageSourceRef source) {
    NSDictionary* file = CFBridgingRelease(CGImageSourceCopyProperties(source, nullptr));
    for (NSDictionary* group in inside(file, kCGImagePropertyGroups, NSArray.class)) {
        NSString* type = inside(group, kCGImagePropertyGroupType, NSString.class);
        if ([type isEqualToString:(__bridge NSString*)kCGImagePropertyGroupTypeStereoPair]) {
            return group;
        }
    }
    return nil;
}

NSArray<NSNumber*>* numbers(NSDictionary* picture, CFStringRef part, CFStringRef key, NSUInteger count) {
    NSDictionary* heif = inside(picture, kCGImagePropertyHEIFDictionary, NSDictionary.class);
    NSArray* list = inside(inside(heif, part, NSDictionary.class), key, NSArray.class);
    if (list.count != count) {
        return nil;
    }
    for (id number in list) {
        if (![number isKindOfClass:NSNumber.class]) {
            return nil;
        }
    }
    return list;
}

float lens_distance(NSDictionary* left, NSDictionary* right) {
    NSArray<NSNumber*>* a = numbers(left, kIIOMetadata_CameraExtrinsicsKey, kIIOCameraExtrinsics_Position, 3);
    NSArray<NSNumber*>* b = numbers(right, kIIOMetadata_CameraExtrinsicsKey, kIIOCameraExtrinsics_Position, 3);
    if (a == nil || b == nil) {
        return 0.0F;
    }
    return std::hypot(b[0].floatValue - a[0].floatValue, b[1].floatValue - a[1].floatValue,
                      b[2].floatValue - a[2].floatValue);
}

}  // namespace

std::optional<StereoPhoto> read_stereo_photo(NSURL* file) {
    CGImageSourceRef source = CGImageSourceCreateWithURL((__bridge CFURLRef)file, nullptr);
    if (source == nullptr) {
        return std::nullopt;
    }
    std::optional<StereoPhoto> found;
    NSDictionary* group = stereo_group(source);
    NSNumber* left = inside(group, kCGImagePropertyGroupImageIndexLeft, NSNumber.class);
    NSNumber* right = inside(group, kCGImagePropertyGroupImageIndexRight, NSNumber.class);
    const std::size_t count = CGImageSourceGetCount(source);
    if (left != nil && right != nil && left.unsignedLongValue < count && right.unsignedLongValue < count) {
        NSDictionary* left_picture = properties(source, left.unsignedLongValue);
        NSArray<NSNumber*>* lens = numbers(left_picture, kIIOMetadata_CameraModelKey, kIIOCameraModel_Intrinsics, 9);
        found = StereoPhoto{left.unsignedLongValue, right.unsignedLongValue,
                            lens_distance(left_picture, properties(source, right.unsignedLongValue)),
                            lens == nil ? 0.0F : lens[0].floatValue};
    }
    CFRelease(source);
    return found;
}

bool write_one_picture(NSURL* photo, std::size_t index, float focal_length, NSURL* to) {
    CGImageSourceRef source = CGImageSourceCreateWithURL((__bridge CFURLRef)photo, nullptr);
    if (source == nullptr) {
        return false;
    }
    bool is_written = false;
    if (CGImageRef picture = CGImageSourceCreateImageAtIndex(source, index, nullptr)) {
        NSDictionary* old = properties(source, index);
        NSMutableDictionary* exif = [NSMutableDictionary dictionary];
        if (NSDictionary* old_exif = inside(old, kCGImagePropertyExifDictionary, NSDictionary.class)) {
            [exif addEntriesFromDictionary:old_exif];
        }
        const auto width = static_cast<double>(CGImageGetWidth(picture));
        if (focal_length > 0.0F && width > 0.0) {
            exif[(__bridge NSString*)kCGImagePropertyExifFocalLenIn35mmFilm] =
                @(std::lround(static_cast<double>(focal_length) * kFilmWidth / width));
        }
        NSMutableDictionary* kept = [NSMutableDictionary dictionary];
        kept[(__bridge NSString*)kCGImagePropertyExifDictionary] = exif;
        kept[(__bridge NSString*)kCGImagePropertyOrientation] = old[(__bridge NSString*)kCGImagePropertyOrientation];
        kept[(__bridge NSString*)kCGImageDestinationLossyCompressionQuality] = @(kPictureQuality);
        if (CGImageDestinationRef file = CGImageDestinationCreateWithURL(
                (__bridge CFURLRef)to, (__bridge CFStringRef)UTTypeHEIC.identifier, 1, nullptr)) {
            CGImageDestinationAddImage(file, picture, (__bridge CFDictionaryRef)kept);
            is_written = CGImageDestinationFinalize(file);
            CFRelease(file);
        }
        CGImageRelease(picture);
    }
    CFRelease(source);
    return is_written;
}

}  // namespace vw::scan
