#include <VWFrameTimes/Race/HeadsetPace.hpp>

#include <VWClient/Debug/PassTimes.hpp>
#include <VWClient/Performance/RouteStop.hpp>
#include <VWClientCore/Timing/FrameTally.hpp>

#include <algorithm>
#include <chrono>
#include <format>
#include <mutex>
#include <thread>

namespace vw::frame_times {
namespace {

using client::FrameParts;
using client::FrameTally;
using client::PassTimes;
using client::RouteStop;

constexpr std::chrono::nanoseconds kGap{1'000'000'000 / 90};
/// Until the chip has found its clock for this view and clouds and names are there.
constexpr int kBefore = 40;

/// Must never change: times of different days are compared by it. It only calculates, so its time says how fast
/// the chip runs at that moment.
NSString* const kFixedWork = @R"(
#include <metal_stdlib>
using namespace metal;
kernel void fixed_work(device float* result [[buffer(0)]], uint i [[thread_position_in_grid]]) {
    float a = i;
    for (int k = 0; k < 400; ++k) {
        a = fma(a, 0.999f, float(k)) * 1.0001f;
    }
    if (a == 1.5f) {
        result[0] = a;
    }
}
)";
constexpr NSUInteger kFixedThreads = 400'000;
/// A headset is busy for 8 to 9 ms of 11.
constexpr double kFillingMilliseconds = 6.0;

id<MTLComputePipelineState> make_fixed_work(id<MTLDevice> device) {
    NSError* error = nil;
    id<MTLLibrary> library = [device newLibraryWithSource:kFixedWork options:nil error:&error];
    NSCAssert(library != nil, @"The fixed work cannot be compiled: %@", error);
    return [device newComputePipelineStateWithFunction:[library newFunctionWithName:@"fixed_work"] error:&error];
}

double milliseconds(id<MTLCommandBuffer> commands) {
    return (commands.GPUEndTime - commands.GPUStartTime) * 1e3;
}

/// What the chip tells on its own thread.
struct Passes {
    std::mutex mutex;
    std::vector<double> corners;
    std::vector<double> pixels;
};

double middle(const std::vector<double>& times) {
    return times.empty() ? 0.0 : FrameTally::percentile(times, 0.5);
}

}  // namespace

HeadsetPace::HeadsetPace(id<MTLDevice> device, id<MTLLibrary> library, NSURL* resources,
                         client::RoutePicture::Size size)
    : device_(device), queue_([device newCommandQueue]), picture_(device, library, resources, size),
      fixed_work_(make_fixed_work(device)),
      fixed_result_([device newBufferWithLength:sizeof(float) options:MTLResourceStorageModePrivate]),
      finished_([device newEvent]) {
    // Long enough for the chip to reach its full speed.
    constexpr NSUInteger kTried = 200;
    id<MTLCommandBuffer> tried = do_fixed_work(kTried);
    [tried waitUntilCompleted];
    filling_ = static_cast<NSUInteger>(kFillingMilliseconds * kTried / milliseconds(tried));
}

std::string HeadsetPace::run(const std::vector<std::string>& views, int pictures) {
    std::string lines = "view,picture ms,corners ms,pixels ms,fixed work ms,fixed works\n";
    for (const auto& stop : client::kRoute) {
        if (views.empty() || std::ranges::find(views, stop.name) != views.end()) {
            lines += measure(stop, pictures);
        }
    }
    return lines;
}

id<MTLCommandBuffer> HeadsetPace::do_fixed_work(NSUInteger times) {
    id<MTLCommandBuffer> commands = [queue_ commandBuffer];
    [commands encodeWaitForEvent:finished_ value:drawn_];
    id<MTLComputeCommandEncoder> encoder = [commands computeCommandEncoder];
    [encoder setComputePipelineState:fixed_work_];
    [encoder setBuffer:fixed_result_ offset:0 atIndex:0];
    [encoder dispatchThreads:MTLSizeMake(kFixedThreads * times, 1, 1) threadsPerThreadgroup:MTLSizeMake(256, 1, 1)];
    [encoder endEncoding];
    [commands commit];
    return commands;
}

std::string HeadsetPace::measure(const RouteStop& stop, int pictures) {
    // People read their files beside the drawing, and only those that were wanted once.
    @autoreleasepool {
        id<MTLCommandBuffer> first = [queue_ commandBuffer];
        picture_.encode(first, stop, FrameParts::all());
        [first commit];
        [first waitUntilCompleted];
    }
    picture_.wait_for_people();

    PassTimes stamps{device_};
    const auto passes = std::make_shared<Passes>();
    std::vector<id<MTLCommandBuffer>> drawn;
    std::vector<id<MTLCommandBuffer>> fixed;
    auto next = std::chrono::steady_clock::now();
    for (int i = -kBefore; i < pictures; ++i) {
        @autoreleasepool {
            next += kGap;
            std::this_thread::sleep_until(next);
            id<MTLCommandBuffer> commands = [queue_ commandBuffer];
            if (i >= 0) {
                stamps.begin_frame();
                picture_.stamp(stamps.stamps(PassTimes::Pass::World));
                stamps.watch(commands, [passes](const client::ChipTimes& times) {
                    const std::scoped_lock lock{passes->mutex};
                    passes->corners.push_back(times[0] * 1e3);
                    passes->pixels.push_back(times[1] * 1e3);
                });
            }
            const auto at = std::chrono::duration<double>(kGap * (i + kBefore)).count();
            picture_.encode(commands, stop, FrameParts::all(), at);
            picture_.stamp({});
            [commands encodeSignalEvent:finished_ value:++drawn_];
            [commands commit];
            id<MTLCommandBuffer> work = do_fixed_work(1);
            do_fixed_work(filling_);
            if (i >= 0) {
                drawn.push_back(commands);
                fixed.push_back(work);
            }
        }
    }
    [fixed.back() waitUntilCompleted];

    std::vector<double> times;
    std::vector<double> fixed_times;
    std::vector<double> in_fixed_works;
    for (std::size_t i = 0; i < drawn.size(); ++i) {
        times.push_back(milliseconds(drawn[i]));
        fixed_times.push_back(milliseconds(fixed[i]));
        in_fixed_works.push_back(times.back() / fixed_times.back());
    }
    const std::scoped_lock lock{passes->mutex};
    return std::format("{},{:.4f},{:.4f},{:.4f},{:.4f},{:.4f}\n", stop.name, middle(times), middle(passes->corners),
                       middle(passes->pixels), middle(fixed_times), middle(in_fixed_works));
}

}  // namespace vw::frame_times
