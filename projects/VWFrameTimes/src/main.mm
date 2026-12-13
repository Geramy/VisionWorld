#include <VWClient/Performance/RouteTimer.hpp>
#include <VWFrameTimes/Check/CloudCheck.hpp>
#include <VWFrameTimes/Check/FarCheck.hpp>
#include <VWFrameTimes/Check/GroundCheck.hpp>
#include <VWFrameTimes/Check/GroundShadowCheck.hpp>
#include <VWFrameTimes/Check/LineCheck.hpp>
#include <VWFrameTimes/Check/MemoryCheck.hpp>
#include <VWFrameTimes/Check/PaceCheck.hpp>
#include <VWFrameTimes/Check/ShadowCheck.hpp>
#include <VWFrameTimes/Check/SkyCheck.hpp>
#include <VWFrameTimes/Check/WornCheck.hpp>
#include <VWFrameTimes/Graphics/StepTimes.hpp>
#include <VWFrameTimes/Models/ModelTimes.hpp>
#include <VWFrameTimes/Race/ShaderRace.hpp>
#include <VWFrameTimes/Shaders/ShaderReport.hpp>
#include <VWFrameTimes/Work/RouteWork.hpp>

#include <cstdio>
#include <cstdlib>
#include <string>

using namespace vw::client;

namespace {

NSString* option(NSString* name, NSString* fallback) {
    NSString* value = [NSUserDefaults.standardUserDefaults stringForKey:name];
    return value != nil ? value : fallback;
}

/// For one eye: what all numbers in docs/ were measured with, or with "-AsHeadset YES" as a headset draws.
RoutePicture::Size picture_size() {
    return {1888, 1792, [NSUserDefaults.standardUserDefaults boolForKey:@"AsHeadset"] != NO};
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

/// Those beside this program, so that a copy of the folder stays an old version.
NSString* own_shaders() {
    return [NSBundle.mainBundle.resourcePath stringByAppendingPathComponent:@"world.metallib"];
}

/// "land" and "people" draw only those. Anything else draws the whole picture.
FrameParts parts_to_draw(NSString* name) {
    if ([name isEqualToString:@"land"]) {
        return FrameParts::only(FramePart::Land).with(FramePart::GroundPictures).with(FramePart::KeptGround).with(FramePart::SoftLand);
    }
    if ([name isEqualToString:@"people"]) {
        return FrameParts::only(FramePart::People);
    }
    return FrameParts::all();
}

std::string race(id<MTLDevice> device, id<MTLLibrary> now, NSString* others) {
    std::vector<vw::frame_times::ShaderRace::Entry> entries{{"now", now}};
    for (NSString* file in [others componentsSeparatedByString:@","]) {
        entries.push_back({file.lastPathComponent.stringByDeletingPathExtension.UTF8String, load(device, file)});
    }
    vw::frame_times::ShaderRace contest{device, [NSURL fileURLWithPath:@VW_GROUND], picture_size(), entries};
    return contest.run(option(@"Turns", @"12").intValue, parts_to_draw(option(@"Parts", @"all")));
}

int check(id<MTLDevice> device, id<MTLLibrary> library, NSString* reference) {
    using vw::frame_times::PaceCheck;
    constexpr int kSkipped = 77;
    PaceCheck pace{device, library, load(device, @VW_MEASURED), [NSURL fileURLWithPath:@VW_GROUND], picture_size()};
    switch (pace.run(PaceCheck::read(reference.UTF8String))) {
        case PaceCheck::Verdict::Good: return EXIT_SUCCESS;
        case PaceCheck::Verdict::TooSlow: return EXIT_FAILURE;
        case PaceCheck::Verdict::MacTooBusy: return kSkipped;
    }
    return EXIT_FAILURE;
}

int check_worn(id<MTLDevice> device, id<MTLLibrary> library, NSString* pictures) {
    using vw::frame_times::WornCheck;
    constexpr int kSkipped = 77;
    NSURL* people = [NSBundle.mainBundle.resourceURL URLByAppendingPathComponent:@"people"];
    const WornCheck worn{device, library, people, picture_size()};
    switch (worn.run(pictures == nil ? nil : [NSURL fileURLWithPath:pictures])) {
        case WornCheck::Verdict::Good: return EXIT_SUCCESS;
        case WornCheck::Verdict::Different: return EXIT_FAILURE;
        case WornCheck::Verdict::NoPeople: return kSkipped;
    }
    return EXIT_FAILURE;
}

void save_pictures(RouteTimer& timer, NSString* folder) {
    for (const auto& stop : kRoute) {
        // Names and signs take a moment to appear.
        constexpr int kPictures = 60;
        for (int i = 0; i < kPictures; ++i) {
            id<MTLCommandBuffer> commands = [timer.queue() commandBuffer];
            timer.picture().encode(commands, stop, FrameParts::all());
            [commands commit];
            [commands waitUntilCompleted];
        }
        NSString* name = [NSString stringWithFormat:@"%s.png", stop.name];
        timer.picture().targets().save(timer.queue(), [[NSURL fileURLWithPath:folder]
                                                URLByAppendingPathComponent:name]);
    }
}

}  // namespace

/// Each of them with -AsHeadset YES: a view as wide as in a headset, and finest in the middle.
/// vw_frame_times [-Turns 5] [-Shaders world.metallib] [-Pictures folder]
/// vw_frame_times -Against one.metallib,two.metallib [-Parts land|people]
/// vw_frame_times -Check reference.txt
/// vw_frame_times -CheckSky YES
/// vw_frame_times -CheckGround YES
/// vw_frame_times -CheckClouds YES
/// vw_frame_times -CheckFar planet.plan [-Pictures folder]
/// vw_frame_times -CheckLine YES [-Pictures folder]
/// vw_frame_times -CheckMemory YES
/// vw_frame_times -CheckShadows YES
/// vw_frame_times -CheckGroundShadows YES
/// vw_frame_times -CheckWorn YES [-Pictures folder]
/// vw_frame_times -CountWork YES [-Parts land|people]
/// vw_frame_times -Steps YES [-Turns 5] [-Pictures folder]
/// vw_frame_times -EachShader YES [-Turns 30] [-View town] [-Whole YES]
/// vw_frame_times -EachShader YES -Counts YES
/// vw_frame_times -Models YES [-Turns 5] [-Pictures folder]
int main() {
    @autoreleasepool {
        id<MTLDevice> device = MTLCreateSystemDefaultDevice();
        id<MTLLibrary> library = load(device, option(@"Shaders", own_shaders()));
        if (NSString* others = option(@"Against", nil)) {
            std::printf("%s", race(device, library, others).c_str());
            return EXIT_SUCCESS;
        }
        if (NSString* reference = option(@"Check", nil)) {
            return check(device, library, reference);
        }
        if ([NSUserDefaults.standardUserDefaults boolForKey:@"CheckMemory"]) {
            return vw::frame_times::MemoryCheck{device}.run() ? EXIT_SUCCESS : EXIT_FAILURE;
        }
        if ([NSUserDefaults.standardUserDefaults boolForKey:@"CheckShadows"]) {
            return vw::frame_times::ShadowCheck{device}.run() ? EXIT_SUCCESS : EXIT_FAILURE;
        }
        if ([NSUserDefaults.standardUserDefaults boolForKey:@"CheckWorn"]) {
            return check_worn(device, library, option(@"Pictures", nil));
        }
        if ([NSUserDefaults.standardUserDefaults boolForKey:@"CheckSky"]) {
            vw::frame_times::SkyCheck sky{device, library, [NSURL fileURLWithPath:@VW_GROUND], picture_size()};
            return sky.run() ? EXIT_SUCCESS : EXIT_FAILURE;
        }
        if ([NSUserDefaults.standardUserDefaults boolForKey:@"CheckClouds"]) {
            return vw::frame_times::CloudCheck{device, library}.run() ? EXIT_SUCCESS : EXIT_FAILURE;
        }
        if (NSString* plan = option(@"CheckFar", nil)) {
            const vw::frame_times::FarCheck far{device, library, [NSURL fileURLWithPath:@VW_GROUND], picture_size()};
            NSString* folder = option(@"Pictures", nil);
            return far.run(plan, folder != nil ? [NSURL fileURLWithPath:folder] : nil) ? EXIT_SUCCESS : EXIT_FAILURE;
        }
        if ([NSUserDefaults.standardUserDefaults boolForKey:@"CheckGround"]) {
            vw::frame_times::GroundCheck ground{device, library, [NSURL fileURLWithPath:@VW_GROUND], picture_size()};
            return ground.run() ? EXIT_SUCCESS : EXIT_FAILURE;
        }
        if ([NSUserDefaults.standardUserDefaults boolForKey:@"CheckGroundShadows"]) {
            vw::frame_times::GroundShadowCheck shadows{device, library, [NSURL fileURLWithPath:@VW_GROUND], picture_size()};
            return shadows.run() ? EXIT_SUCCESS : EXIT_FAILURE;
        }
        if ([NSUserDefaults.standardUserDefaults boolForKey:@"CheckLine"]) {
            NSString* folder = option(@"Pictures", nil);
            vw::frame_times::LineCheck line{device, library, [NSURL fileURLWithPath:@VW_GROUND], picture_size()};
            return line.run(folder == nil ? nil : [NSURL fileURLWithPath:folder]) ? EXIT_SUCCESS : EXIT_FAILURE;
        }
        if ([NSUserDefaults.standardUserDefaults boolForKey:@"CountWork"]) {
            vw::frame_times::RouteWork work{device, library, [NSURL fileURLWithPath:@VW_GROUND], picture_size()};
            std::printf("%s", work.run(parts_to_draw(option(@"Parts", @"all"))).c_str());
            return EXIT_SUCCESS;
        }
        if ([NSUserDefaults.standardUserDefaults boolForKey:@"Steps"]) {
            vw::frame_times::StepTimes steps{device, library, [NSURL fileURLWithPath:@VW_GROUND], picture_size()};
            NSString* folder = option(@"Pictures", nil);
            std::printf("%s", steps.run(option(@"Turns", @"5").intValue,
                                        folder != nil ? [NSURL fileURLWithPath:folder] : nil).c_str());
            return EXIT_SUCCESS;
        }
        if ([NSUserDefaults.standardUserDefaults boolForKey:@"EachShader"]) {
            const vw::frame_times::ShaderReport report{device, library, [NSURL fileURLWithPath:@VW_GROUND], picture_size()};
            if ([NSUserDefaults.standardUserDefaults boolForKey:@"Counts"]) {
                std::printf("%s", report.facts().c_str());
                return EXIT_SUCCESS;
            }
            const auto times = report.run(option(@"Turns", @"30").intValue, option(@"View", @"").UTF8String,
                                          [NSUserDefaults.standardUserDefaults boolForKey:@"Whole"]);
            std::printf("%s\n%s", times.c_str(), report.facts().c_str());
            return EXIT_SUCCESS;
        }
        if ([NSUserDefaults.standardUserDefaults boolForKey:@"Models"]) {
            vw::frame_times::ModelTimes models{device, library, picture_size()};
            NSString* folder = option(@"Pictures", nil);
            std::printf("%s", models.run(option(@"Turns", @"5").intValue,
                                         folder != nil ? [NSURL fileURLWithPath:folder] : nil).c_str());
            return EXIT_SUCCESS;
        }
        RouteTimer timer{device, library, [NSURL fileURLWithPath:@VW_GROUND], picture_size()};
        if (NSString* folder = option(@"Pictures", nil)) {
            save_pictures(timer, folder);
            return EXIT_SUCCESS;
        }
        std::printf("%s, %.2f million pixels for both eyes\n", device.name.UTF8String,
                    static_cast<double>(timer.picture().targets().pixels()) / 1e6);
        std::printf("%s", timer.run({.turns = option(@"Turns", @"5").intValue}).c_str());
        return EXIT_SUCCESS;
    }
}
