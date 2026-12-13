#include <VWFrameTimes/Work/RouteWork.hpp>

#include <VWClientCore/Timing/FrameTally.hpp>
#include <VWFrameTimes/Work/CountedCommands.hpp>
#include <VWFrameTimes/Work/Instructions.hpp>

#include <format>
#include <vector>

namespace vw::frame_times {
namespace {

constexpr double kFrameSeconds = 1.0 / 90.0;
/// Three seconds. Until then people appear, and what is kept from one picture to the next is made.
constexpr int kPicturesBefore = 270;
constexpr int kPictures = 90;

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
                const auto before = Instructions::of_program();
                picture_.encode(commands, stop, parts, shown_at += kFrameSeconds);
                const auto after = Instructions::of_program();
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
