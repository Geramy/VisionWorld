#include <VWFrameTimes/Heavy/HeavyLoads.hpp>
#include <VWFrameTimes/Heavy/LeaveCheck.hpp>
#include <VWFrameTimes/Heavy/SkinCheck.hpp>

#include <cstdio>
#include <cstdlib>

using vw::frame_times::HeavyLoads;

namespace {

constexpr int kSkipped = 77;

template <typename Check>
int check(id<MTLDevice> device, id<MTLLibrary> library) {
    using Verdict = typename Check::Verdict;
    NSURL* people = [NSBundle.mainBundle.resourceURL URLByAppendingPathComponent:@"people"];
    const auto verdict = Check{device, library, people}.run();
    return verdict == Verdict::NoPeople ? kSkipped : verdict == Verdict::Good ? EXIT_SUCCESS : EXIT_FAILURE;
}

}  // namespace

/// vw_heavy_loads -Count YES    what each heavy scene asks of both chips, also on a busy Mac
/// vw_heavy_loads -Time YES [-Turns 3]    milliseconds, only on a quiet one
/// vw_heavy_loads -Arrive YES
/// vw_heavy_loads -Pictures folder
/// vw_heavy_loads -CheckSkins YES
/// vw_heavy_loads -CheckLeaving YES
/// tools/performance/heavy_loads.py runs it.
int main() {
    @autoreleasepool {
        // As for vw_frame_times.
        constexpr vw::client::RoutePicture::Size kPicture{1888, 1792};
        NSUserDefaults* settings = NSUserDefaults.standardUserDefaults;
        id<MTLDevice> device = MTLCreateSystemDefaultDevice();
        NSError* error = nil;
        id<MTLLibrary> library = [device newLibraryWithURL:[NSURL fileURLWithPath:@VW_SHADERS] error:&error];
        if (library == nil) {
            std::fprintf(stderr, "%s\n", error.description.UTF8String);
            return EXIT_FAILURE;
        }
        if ([settings boolForKey:@"CheckSkins"]) {
            return check<vw::frame_times::SkinCheck>(device, library);
        }
        if ([settings boolForKey:@"CheckLeaving"]) {
            return check<vw::frame_times::LeaveCheck>(device, library);
        }
        HeavyLoads loads{device, library, [NSURL fileURLWithPath:@VW_GROUND], kPicture};
        if (NSString* folder = [settings stringForKey:@"Pictures"]) {
            loads.save_pictures([NSURL fileURLWithPath:folder]);
        }
        if ([settings boolForKey:@"Arrive"]) {
            std::printf("%s", loads.arrive().c_str());
        }
        if ([settings boolForKey:@"Count"]) {
            std::printf("%s", loads.count().c_str());
        }
        if ([settings boolForKey:@"Time"]) {
            const auto turns = [settings integerForKey:@"Turns"];
            std::printf("%s", loads.time(turns > 0 ? static_cast<int>(turns) : 3).c_str());
        }
        return EXIT_SUCCESS;
    }
}
