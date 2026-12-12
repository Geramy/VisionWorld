#include <VWClient/Performance/RouteTimer.hpp>

#include <cstdio>
#include <cstdlib>
#include <string>

using namespace vw::client;

namespace {

/// About what the headset draws for one eye.
constexpr RoutePicture::Size kPicture{1888, 1792};

NSString* option(NSString* name, NSString* fallback) {
    NSString* value = [NSUserDefaults.standardUserDefaults stringForKey:name];
    return value != nil ? value : fallback;
}

void save_pictures(RouteTimer& timer, NSString* folder) {
    for (const auto& stop : kRoute) {
        id<MTLCommandBuffer> commands = [timer.queue() commandBuffer];
        timer.picture().encode(commands, stop, FrameParts::all());
        [commands commit];
        NSString* name = [NSString stringWithFormat:@"%s.png", stop.name];
        timer.picture().save(timer.queue(), [[NSURL fileURLWithPath:folder]
                                                URLByAppendingPathComponent:name]);
    }
}

}  // namespace

/// vw_frame_times [-Pictures folder] [-Turns 5] [-Shaders world.metallib]
int main() {
    @autoreleasepool {
        id<MTLDevice> device = MTLCreateSystemDefaultDevice();
        NSError* error = nil;
        NSURL* shaders = [NSURL fileURLWithPath:option(@"Shaders", @VW_SHADERS)];
        id<MTLLibrary> library = [device newLibraryWithURL:shaders error:&error];
        if (library == nil) {
            std::fprintf(stderr, "%s\n", error.description.UTF8String);
            return EXIT_FAILURE;
        }
        RouteTimer timer{device, library, [NSURL fileURLWithPath:@VW_GROUND], kPicture};
        if (NSString* folder = option(@"Pictures", nil)) {
            save_pictures(timer, folder);
            return EXIT_SUCCESS;
        }
        std::printf("%s, %lu x %lu for each eye\n", device.name.UTF8String,
                    static_cast<unsigned long>(kPicture.width), static_cast<unsigned long>(kPicture.height));
        std::printf("%s", timer.run({.turns = option(@"Turns", @"5").intValue}).c_str());
        return EXIT_SUCCESS;
    }
}
