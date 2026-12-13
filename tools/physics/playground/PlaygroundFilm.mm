#import "PlaygroundFilm.h"

#import <Metal/Metal.h>

namespace {

constexpr int kPicturesPerSecond = 30;
constexpr int kStepsPerPicture = 1;

/// From beside the camera at the tower, and then at the pyramid.
void throw_at_times(vw::playground::Playground& playground, int picture) {
    const auto throw_ball = [&playground](float east, float speed_east) {
        const auto out = playground.up().cross(playground.east()) * -1.0F;
        playground.throw_ball(
            playground.east() * east + playground.up() * 2.0F + out * 9.0F,
            playground.east() * speed_east + playground.up() * 4.5F + out * -24.0F, true);
    };
    if (picture == 2 * kPicturesPerSecond) {
        throw_ball(-3.0F, 0.0F);
    } else if (picture == 4 * kPicturesPerSecond) {
        throw_ball(1.0F, 6.5F);
    }
}

}  // namespace

@implementation PlaygroundFilm

+ (BOOL)write:(PlaygroundScene*)shown to:(NSString*)folder seconds:(double)seconds {
    [NSFileManager.defaultManager createDirectoryAtPath:folder
                            withIntermediateDirectories:YES
                                             attributes:nil
                                                  error:nil];
    auto* renderer = [SCNRenderer rendererWithDevice:MTLCreateSystemDefaultDevice() options:nil];
    renderer.scene = shown.scene;
    renderer.pointOfView = shown.camera;
    [shown lookTo:0.0 tilt:-0.1];
    const auto pictures = static_cast<int>(seconds * kPicturesPerSecond);
    for (int picture = 0; picture < pictures; ++picture) {
        @autoreleasepool {
            throw_at_times(shown.playground, picture);
            for (int step = 0; step < kStepsPerPicture; ++step) {
                shown.playground.step();
            }
            [shown show];
            auto* image = [renderer snapshotAtTime:picture * 1.0 / kPicturesPerSecond
                                          withSize:CGSizeMake(1280, 720)
                                  antialiasingMode:SCNAntialiasingModeMultisampling4X];
            auto* bits = [[NSBitmapImageRep alloc] initWithData:image.TIFFRepresentation];
            auto* data = [bits representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
            auto* name = [NSString stringWithFormat:@"%04d.png", picture];
            if (![data writeToFile:[folder stringByAppendingPathComponent:name] atomically:YES]) {
                return NO;
            }
        }
    }
    return YES;
}

@end
