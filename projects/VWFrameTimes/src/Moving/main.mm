#include <VWFrameTimes/Moving/MovingWork.hpp>

#include <cstdio>
#include <cstdlib>
#include <exception>

/// vw_moving_work: prints what moving the world costs; see docs/Performance.md.
int main() {
    @autoreleasepool {
        id<MTLDevice> device = MTLCreateSystemDefaultDevice();
        NSError* error = nil;
        id<MTLLibrary> library = [device newLibraryWithURL:[NSURL fileURLWithPath:@VW_SHADERS] error:&error];
        if (library == nil) {
            std::fprintf(stderr, "%s\n", error.description.UTF8String);
            return EXIT_FAILURE;
        }
        try {
            std::printf("%s", vw::frame_times::MovingWork{device, library}.run().c_str());
        } catch (const std::exception& problem) {
            std::fprintf(stderr, "%s\n", problem.what());
            return EXIT_FAILURE;
        }
        return EXIT_SUCCESS;
    }
}
