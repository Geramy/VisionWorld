#include <VWClient/Performance/RouteTimer.hpp>
#include <VWFrameTimes/Race/ShaderRace.hpp>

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

id<MTLLibrary> load(id<MTLDevice> device, NSString* file) {
    NSError* error = nil;
    id<MTLLibrary> library = [device newLibraryWithURL:[NSURL fileURLWithPath:file] error:&error];
    if (library == nil) {
        std::fprintf(stderr, "%s\n", error.description.UTF8String);
        std::exit(EXIT_FAILURE);
    }
    return library;
}

/// "land" draws only that. Anything else draws the whole picture.
FrameParts parts_to_race(NSString* name) {
    if ([name isEqualToString:@"land"]) {
        return FrameParts::only(FramePart::Land);
    }
    return FrameParts::all();
}

std::string race(id<MTLDevice> device, id<MTLLibrary> now, NSString* others) {
    std::vector<vw::frame_times::ShaderRace::Entry> entries{{"now", now}};
    for (NSString* file in [others componentsSeparatedByString:@","]) {
        entries.push_back({file.lastPathComponent.stringByDeletingPathExtension.UTF8String, load(device, file)});
    }
    vw::frame_times::ShaderRace contest{device, [NSURL fileURLWithPath:@VW_GROUND], kPicture, entries};
    return contest.run(option(@"Turns", @"12").intValue, parts_to_race(option(@"Parts", @"all")));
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

/// vw_frame_times [-Turns 5] [-Shaders world.metallib] [-Pictures folder]
/// vw_frame_times -Against one.metallib,two.metallib [-Parts land]
int main() {
    @autoreleasepool {
        id<MTLDevice> device = MTLCreateSystemDefaultDevice();
        id<MTLLibrary> library = load(device, option(@"Shaders", @VW_SHADERS));
        if (NSString* others = option(@"Against", nil)) {
            std::printf("%s", race(device, library, others).c_str());
            return EXIT_SUCCESS;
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
