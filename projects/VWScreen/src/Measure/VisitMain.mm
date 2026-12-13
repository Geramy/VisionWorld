#include <VWClient/Debug/MemoryUse.hpp>
#import <VWClient/Look/SkinChoice.h>
#import <VWClient/Look/FigureDisplay.h>
#include <VWScreen/Measure/ClothesCheck.hpp>
#include <VWScreen/Measure/MetalList.hpp>
#include <VWScreen/Measure/PicturesCheck.hpp>
#include <VWScreen/Measure/UnseenVisit.hpp>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <vector>

using vw::client::MemoryUse;
using vw::measure::MetalList;
using vw::measure::UnseenVisit;

namespace {

double number(NSString* name, double fallback) {
    NSString* value = [NSUserDefaults.standardUserDefaults stringForKey:name];
    return value != nil ? value.doubleValue : fallback;
}

/// As "30:32:400:850,60:60.1:10:20": from when to when, in seconds, and points from the left and from the top.
std::vector<UnseenVisit::Plan::Tap> taps_of(NSString* words) {
    std::vector<UnseenVisit::Plan::Tap> taps;
    for (NSString* word in [words componentsSeparatedByString:@","]) {
        NSArray<NSString*>* parts = [word componentsSeparatedByString:@":"];
        if (parts.count == 4) {
            taps.push_back({parts[0].doubleValue, parts[1].doubleValue, {parts[2].floatValue, parts[3].floatValue}});
        }
    }
    return taps;
}

void list_memory(id<MTLDevice> device, const char* when) {
    std::printf("%s. %s\n%s\n", when, MemoryUse::now().in_words().c_str(), MetalList::in_words(device).c_str());
    std::fflush(stdout);
}

/// Puts on the skin that the player has without painting, made into a picture first.
void put_skin_on(VWSkinChoice* skins, id<MTLDevice> device) {
    [skins templateWithCompletion:^(NSData* picture) {
      NSURL* file = [NSFileManager.defaultManager.temporaryDirectory URLByAppendingPathComponent:@"vw_visit-skin.png"];
      [picture writeToURL:file atomically:YES];
      list_memory(device, "The picture for a skin is there");
      [skins chooseSkin:file isOfMakeHuman:NO completion:^(NSString* problem) {
        [NSFileManager.defaultManager removeItemAtURL:file error:nil];
        list_memory(device, problem == nil ? "The skin is on" : problem.UTF8String);
      }];
    }];
}

}  // namespace

/// vw_visit -ServerAddress 127.0.0.1:7777 [-TestPerson Ada] [-Seconds 120] [-Walk YES] [-Visits 1]
///          [-ListEvery 30] [-Picture name] [-LookLeft 90] [-LookUp 10] [-AvatarAfter 40] [-SkinAfter 60]
///          [-Taps 30:32:400:850,60:60.1:10:20]
/// vw_visit -CheckClothes YES
/// vw_visit -CheckPictures YES
/// Visits a world without a window and lists the memory that it takes.
int main() {
    @autoreleasepool {
        id<MTLDevice> device = MTLCreateSystemDefaultDevice();
        MetalList::begin(device);
        NSError* error = nil;
        id<MTLLibrary> shaders = [device newLibraryWithURL:[NSURL fileURLWithPath:@VW_SHADERS] error:&error];
        if (shaders == nil) {
            std::fprintf(stderr, "%s\n", error.description.UTF8String);
            return EXIT_FAILURE;
        }
        NSUserDefaults* settings = NSUserDefaults.standardUserDefaults;
        if ([settings boolForKey:@"CheckClothes"]) {
            NSURL* people = [NSBundle.mainBundle.resourceURL URLByAppendingPathComponent:@"people"];
            return vw::measure::ClothesCheck::run(device, shaders, people);
        }
        if ([settings boolForKey:@"CheckPictures"]) {
            return vw::measure::PicturesCheck::run(device);
        }
        const UnseenVisit::Plan plan{.seconds = number(@"Seconds", 120.0),
                                     .walks = [settings boolForKey:@"Walk"] == YES,
                                     .looks_left = number(@"LookLeft", 0.0),
                                     .looks_up = number(@"LookUp", 0.0),
                                     .picture = [settings stringForKey:@"Picture"],
                                     .taps = taps_of([settings stringForKey:@"Taps"])};
        const auto visits = static_cast<int>(number(@"Visits", 1.0));
        const auto pause = std::max(number(@"ListEvery", 30.0), 1.0);
        // Static, as blocks look at it until the program ends.
        static const UnseenVisit world{device, shaders};
        list_memory(device, "Before the world");
        std::thread{[&] {
            for (int i = 0; i < visits; ++i) {
                world.run(plan);
                list_memory(device, "After leaving");
            }
            std::exit(EXIT_SUCCESS);
        }}.detach();
        NSTimer* timer = [NSTimer scheduledTimerWithTimeInterval:pause repeats:YES block:^(NSTimer*) {
          list_memory(device, "In the world");
        }];
        static_cast<void>(timer);
        // As the page for the avatar does.
        [[maybe_unused]] static VWFigureDisplay* figure = nil;
        if (const auto after = number(@"AvatarAfter", 0.0); after > 0.0) {
            dispatch_after(dispatch_time(DISPATCH_TIME_NOW, static_cast<std::int64_t>(after * NSEC_PER_SEC)),
                           dispatch_get_main_queue(), ^{
                             static_cast<void>([world.engine().avatarEditor begin]);
                             CAMetalLayer* layer = [CAMetalLayer layer];
                             layer.drawableSize = CGSizeMake(900, 1400);
                             figure = [world.engine().avatarEditor displayIn:layer];
                           });
        }
        VWSkinChoice* skins = [[VWSkinChoice alloc] initWithEditor:world.engine().avatarEditor];
        if (const auto after = number(@"SkinAfter", 0.0); after > 0.0) {
            dispatch_after(dispatch_time(DISPATCH_TIME_NOW, static_cast<std::int64_t>(after * NSEC_PER_SEC)),
                           dispatch_get_main_queue(), ^{
                             if ([world.engine().avatarEditor begin]) {
                                 put_skin_on(skins, device);
                             }
                           });
        }
        [NSRunLoop.mainRunLoop run];
    }
    return EXIT_SUCCESS;
}
