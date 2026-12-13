#include <VWClient/Debug/MemoryUse.hpp>
#include <VWScreen/Measure/MetalList.hpp>
#include <VWScreen/Measure/UnseenVisit.hpp>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <thread>

using vw::client::MemoryUse;
using vw::measure::MetalList;
using vw::measure::UnseenVisit;

namespace {

double number(NSString* name, double fallback) {
    NSString* value = [NSUserDefaults.standardUserDefaults stringForKey:name];
    return value != nil ? value.doubleValue : fallback;
}

void list_memory(id<MTLDevice> device, const char* when) {
    std::printf("%s. %s\n%s\n", when, MemoryUse::now().in_words().c_str(), MetalList::in_words(device).c_str());
    std::fflush(stdout);
}

}  // namespace

/// vw_visit -ServerAddress 127.0.0.1:7777 [-TestPerson Ada] [-Seconds 120] [-Walk YES] [-Visits 1]
///          [-ListEvery 30] [-Picture name] [-LookLeft 90] [-LookUp 10]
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
        const UnseenVisit::Plan plan{.seconds = number(@"Seconds", 120.0),
                                     .walks = [settings boolForKey:@"Walk"] == YES,
                                     .looks_left = number(@"LookLeft", 0.0),
                                     .looks_up = number(@"LookUp", 0.0),
                                     .picture = [settings stringForKey:@"Picture"]};
        const auto visits = static_cast<int>(number(@"Visits", 1.0));
        const auto pause = std::max(number(@"ListEvery", 30.0), 1.0);
        const UnseenVisit world{device, shaders};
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
        [NSRunLoop.mainRunLoop run];
    }
    return EXIT_SUCCESS;
}
