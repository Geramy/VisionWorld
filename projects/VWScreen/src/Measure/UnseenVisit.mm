#include <VWScreen/Measure/UnseenVisit.hpp>

#include <VWClient/App/Visit.hpp>
#include <VWClient/Debug/PictureFile.hpp>
#include <VWClientCore/Touch/ScreenEye.hpp>
#include <VWScreen/Input/ScreenEvents.hpp>
#include <VWScreen/Visit/ScreenVisit.hpp>

#import <QuartzCore/QuartzCore.h>
#import <VWClient/App/OptionPage.h>

#include <cstdint>
#include <memory>
#include <numbers>
#include <vector>

namespace vw::measure {
namespace {

/// About what the headset draws for one eye.
constexpr NSUInteger kWidth = 1888;
constexpr NSUInteger kHeight = 1792;
/// Points on the screen for each frame: a whole turn takes about a minute.
constexpr float kTurnPoints = 1.0F;
constexpr std::int64_t kFinger = 1;

id<MTLTexture> make_picture(id<MTLDevice> device) {
    MTLTextureDescriptor* descriptor =
        [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:client::ScreenPicture::kFormats.color
                                                           width:kWidth
                                                          height:kHeight
                                                       mipmapped:NO];
    descriptor.usage = MTLTextureUsageRenderTarget;
    descriptor.storageMode = MTLStorageModeShared;
    id<MTLTexture> picture = [device newTextureWithDescriptor:descriptor];
    picture.label = @"Picture in place of a window";
    return picture;
}

/// A bright board in place of the painted one. Its rows stand where they always do.
CGImageRef make_options(VWOptionPage* page) CF_RETURNS_RETAINED {
    constexpr CGFloat kPixelsInPoint = 3;
    const auto note = page.note.length > 0 ? VWOptionPage.noteHeight + VWOptionPage.gap : 0;
    const auto height = VWOptionPage.titleHeight + note +
                        static_cast<CGFloat>(page.rows.count) * (VWOptionPage.rowHeight + VWOptionPage.gap);
    CGColorSpaceRef colors = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGContextRef context = CGBitmapContextCreate(nullptr, static_cast<std::size_t>(VWOptionPage.width * kPixelsInPoint),
                                                 static_cast<std::size_t>(height * kPixelsInPoint), 8, 0, colors,
                                                 kCGImageAlphaPremultipliedLast);
    CGContextSetGrayFillColor(context, 0.9, 1);
    CGContextFillRect(context, CGRectInfinite);
    CGImageRef picture = CGBitmapContextCreateImage(context);
    CGContextRelease(context);
    CGColorSpaceRelease(colors);
    return picture;
}

void save(id<MTLTexture> picture, NSString* name) {
    std::vector<client::PictureFile::Pixel> pixels(kWidth * kHeight);
    [picture getBytes:pixels.data()
          bytesPerRow:kWidth * sizeof(pixels[0])
           fromRegion:MTLRegionMake2D(0, 0, kWidth, kHeight)
          mipmapLevel:0];
    client::PictureFile::write(pixels, kWidth, kHeight, name);
}

/// As a finger would turn the view.
client::ViewTurned turned(const client::ScreenShape& shape, double left, double up) {
    client::ScreenEye eye{0.0F};
    eye.fit(shape);
    const auto points = eye.points_per_unit() / client::ScreenEye::kDragGain * std::numbers::pi_v<float> / 180.0F;
    return {.right = static_cast<float>(left) * points, .down = static_cast<float>(up) * points};
}

}  // namespace

UnseenVisit::UnseenVisit(id<MTLDevice> device, id<MTLLibrary> shaders)
    : device_(device), shaders_(shaders), engine_([VWWorldEngine new]) {
    VWWorldEngine* __weak engine = engine_;
    [engine_ onOptions:^(VWOptionPage* page) {
      if (CGImageRef picture = make_options(page)) {
          [engine showOptions:picture page:page];
          CGImageRelease(picture);
      }
    }];
    [engine_ onPageNeeded:^(NSString*) {}];
    [engine_ findServer];
}

void UnseenVisit::run(const Plan& plan) const {
    @autoreleasepool {
        client::ScreenEvents events;
        const client::ScreenShape shape{.width = kWidth / 2.0F, .height = kHeight / 2.0F};
        events.add(shape);
        events.add(turned(shape, plan.looks_left, plan.looks_up));
        if (plan.walks) {
            events.add(client::KeyChanged{client::WalkKey::Forward, true});
        }
        const auto visit = [engine_ beginVisit];
        const auto world = std::make_unique<client::ScreenVisit>(device_, shaders_, *visit, engine_.menu, events);
        id<MTLTexture> picture = make_picture(device_);
        id<MTLCommandBuffer> last = nil;
        const auto begin = CACurrentMediaTime();
        const auto end = begin + plan.seconds;
        auto tap = plan.taps.begin();
        bool is_down = false;
        for (auto shown_at = CACurrentMediaTime(); shown_at < end; shown_at += 1.0 / plan.pictures_per_second) {
            @autoreleasepool {
                [NSThread sleepForTimeInterval:shown_at - CACurrentMediaTime()];
                if (plan.walks) {
                    events.add(client::ViewTurned{kTurnPoints, 0.0F});
                }
                if (is_down && shown_at - begin >= tap->ends_at) {
                    events.add(client::FingerUp{kFinger});
                    ++tap;
                    is_down = false;
                } else if (!is_down && tap != plan.taps.end() && shown_at - begin >= tap->begins_at) {
                    events.add(client::FingerDown{kFinger, tap->spot});
                    is_down = true;
                }
                world->draw(picture, shown_at, [&](id<MTLCommandBuffer> commands) { last = commands; });
            }
        }
        [last waitUntilCompleted];
        if (plan.picture != nil) {
            save(picture, plan.picture);
        }
    }
}

}  // namespace vw::measure
