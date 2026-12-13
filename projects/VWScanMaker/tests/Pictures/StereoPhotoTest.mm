#include <VWScanMaker/Pictures/StereoPhoto.hpp>

#include <VWScanMaker/Pictures/PictureFolder.hpp>

#include "TestFolder.hpp"

#import <ImageIO/ImageIO.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>

#include <gtest/gtest.h>

namespace vw::scan {
namespace {

constexpr std::size_t kWidth = 64;
constexpr double kFocalLength = 48.0;
constexpr double kLensDistance = 0.0638;

#define VW_KEY(name) (__bridge NSString*)name

NSDictionary* side(bool is_left) {
    NSString* which = is_left ? VW_KEY(kCGImagePropertyGroupImageIsLeftImage) : VW_KEY(kCGImagePropertyGroupImageIsRightImage);
    return @{
        VW_KEY(kCGImagePropertyGroups) : @{
            VW_KEY(kCGImagePropertyGroupIndex) : @0,
            VW_KEY(kCGImagePropertyGroupType) : VW_KEY(kCGImagePropertyGroupTypeStereoPair),
            VW_KEY(kCGImagePropertyGroupImageDisparityAdjustment) : @0,
            which : @YES,
        },
        VW_KEY(kCGImagePropertyHEIFDictionary) : @{
            VW_KEY(kIIOMetadata_CameraExtrinsicsKey) : @{
                VW_KEY(kIIOCameraExtrinsics_Position) : @[ @(is_left ? 0.0 : kLensDistance), @0, @0 ],
                VW_KEY(kIIOCameraExtrinsics_Rotation) : @[ @1, @0, @0, @0, @1, @0, @0, @0, @1 ],
            },
            VW_KEY(kIIOMetadata_CameraModelKey) : @{
                VW_KEY(kIIOCameraModel_ModelType) : VW_KEY(kIIOCameraModelType_SimplifiedPinhole),
                VW_KEY(kIIOCameraModel_Intrinsics) : @[ @(kFocalLength), @0, @32, @0, @(kFocalLength), @32, @0, @0, @1 ],
            },
        },
    };
}

#undef VW_KEY

CGImageRef gray_picture() {
    CGColorSpaceRef colors = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGContextRef context = CGBitmapContextCreate(nullptr, kWidth, kWidth, 8, 0, colors,
                                                 static_cast<CGBitmapInfo>(kCGImageAlphaNoneSkipLast));
    CGContextSetGrayFillColor(context, 0.5, 1.0);
    CGContextFillRect(context, CGRectMake(0, 0, kWidth, kWidth));
    CGImageRef picture = CGBitmapContextCreateImage(context);
    CGContextRelease(context);
    CGColorSpaceRelease(colors);
    return picture;
}

/// Writes as many pictures as there are descriptions, as the glasses do for both eyes.
void write_photo(NSURL* to, NSArray<NSDictionary*>* descriptions) {
    CGImageDestinationRef file = CGImageDestinationCreateWithURL(
        (__bridge CFURLRef)to, (__bridge CFStringRef)UTTypeHEIC.identifier, descriptions.count, nullptr);
    CGImageRef picture = gray_picture();
    for (NSDictionary* description in descriptions) {
        CGImageDestinationAddImage(file, picture, (__bridge CFDictionaryRef)description);
    }
    ASSERT_TRUE(CGImageDestinationFinalize(file));
    CGImageRelease(picture);
    CFRelease(file);
}

TEST(StereoPhotoTest, FindsBothPicturesAndTheLenses) {
    const TestFolder folder;
    write_photo(folder.file(@"a.heic"), @[ side(true), side(false) ]);
    const auto photo = read_stereo_photo(folder.file(@"a.heic"));
    ASSERT_TRUE(photo);
    EXPECT_EQ(photo->left, 0U);
    EXPECT_EQ(photo->right, 1U);
    EXPECT_NEAR(photo->lens_distance, kLensDistance, 1e-5);
    EXPECT_NEAR(photo->focal_length, kFocalLength, 1e-2);
}

TEST(StereoPhotoTest, DoesNotMixUpLeftAndRight) {
    const TestFolder folder;
    write_photo(folder.file(@"a.heic"), @[ side(false), side(true) ]);
    const auto photo = read_stereo_photo(folder.file(@"a.heic"));
    ASSERT_TRUE(photo);
    EXPECT_EQ(photo->left, 1U);
    EXPECT_EQ(photo->right, 0U);
}

TEST(StereoPhotoTest, SaysNothingForOtherFiles) {
    const TestFolder folder;
    write_photo(folder.file(@"a.heic"), @[ @{} ]);
    EXPECT_FALSE(read_stereo_photo(folder.file(@"a.heic")));
    [@"not a picture" writeToURL:folder.file(@"b.heic") atomically:NO encoding:NSUTF8StringEncoding error:nil];
    EXPECT_FALSE(read_stereo_photo(folder.file(@"b.heic")));
    EXPECT_FALSE(read_stereo_photo(folder.file(@"missing.heic")));
}

TEST(PictureFolderTest, CutsSpatialPhotosAndKeepsTheOthers) {
    const TestFolder photos;
    const TestFolder pictures;
    write_photo(photos.file(@"a.heic"), @[ side(true), side(false) ]);
    write_photo(photos.file(@"b.heic"), @[ @{} ]);
    [@"{}" writeToURL:photos.file(@"cameras.json") atomically:NO encoding:NSUTF8StringEncoding error:nil];

    PictureFolder folder{photos.url(), pictures.url()};
    EXPECT_EQ(folder.picture_count(), 3U);
    EXPECT_EQ(folder.stereo_count(), 1U);
    EXPECT_TRUE(folder.unreadable().empty());
    for (NSString* name in @[ @"a_L.heic", @"a_R.heic", @"b.heic" ]) {
        EXPECT_TRUE([pictures.file(name) checkResourceIsReachableAndReturnError:nil]) << name.UTF8String;
    }

    EXPECT_TRUE(folder.pairs().empty());
    const simd_quatf straight = simd_quaternion(0.0F, 0.0F, 0.0F, 1.0F);
    folder.set_place("a_L.heic", {simd_make_float3(1.0F, 0.0F, 0.0F), straight});
    folder.set_place("a_R.heic", {simd_make_float3(2.0F, 0.0F, 0.0F), straight});
    const auto pairs = folder.pairs();
    ASSERT_EQ(pairs.size(), 1U);
    EXPECT_FLOAT_EQ(pairs[0].right.x - pairs[0].left.x, 1.0F);
    EXPECT_FLOAT_EQ(pairs[0].picture_up.y, 1.0F);
}

}  // namespace
}  // namespace vw::scan
