#include <VWFrameTimes/Work/RouteWork.hpp>

#include <VWClientCore/Timing/FrameTally.hpp>
#include <VWFrameTimes/Work/CountedCommands.hpp>

#include <libproc.h>
#include <unistd.h>

#include <cstdint>
#include <format>
#include <vector>

namespace vw::frame_times {
namespace {

constexpr double kFrameSeconds = 1.0 / 90.0;
/// Three seconds. Until then people appear, and what is kept from one picture to the next is made.
constexpr int kPicturesBefore = 270;
constexpr int kPictures = 90;

/// All that this program has carried out so far.
std::uint64_t instructions() {
    rusage_info_v4 usage{};
    proc_pid_rusage(getpid(), RUSAGE_INFO_V4, reinterpret_cast<rusage_info_t*>(&usage));
    return usage.ri_instructions;
}

}  // namespace

RouteWork::RouteWork(id<MTLDevice> device, id<MTLLibrary> library, NSURL* resources,
                     client::RoutePicture::Size size)
    : queue_([device newCommandQueue]),
      picture_(device, library, resources, size) {}

std::string RouteWork::run(client::FrameParts parts) {
    std::string table = "view,thousand instructions,draws,triangles,bytes\n";
    double shown_at = 0.0;
    for (const auto& stop : client::kRoute) {
        std::vector<double> thousands;
        for (int i = 0; i < kPicturesBefore + kPictures; ++i) {
            @autoreleasepool {
                id<MTLCommandBuffer> commands = [queue_ commandBuffer];
                const auto before = instructions();
                picture_.encode(commands, stop, parts, shown_at += kFrameSeconds);
                const auto after = instructions();
                if (i >= kPicturesBefore) {
                    thousands.push_back(static_cast<double>(after - before) / 1e3);
                }
                [commands commit];
                [commands waitUntilCompleted];
            }
        }
        DrawnWork work;
        @autoreleasepool {
            id<MTLCommandBuffer> commands = [queue_ commandBuffer];
            picture_.encode(counted(commands, work), stop, parts, shown_at += kFrameSeconds);
            [commands commit];
            [commands waitUntilCompleted];
        }
        table += std::format("{},{:.0f},{},{},{}\n", stop.name, client::FrameTally::percentile(thousands, 0.5),
                             work.draws, work.triangles, work.bytes);
    }
    return table;
}

}  // namespace vw::frame_times
