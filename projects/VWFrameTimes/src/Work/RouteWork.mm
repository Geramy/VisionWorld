#include <VWFrameTimes/Work/RouteWork.hpp>

#include <VWClientCore/Timing/FrameTally.hpp>
#include <VWFrameTimes/Work/CountedCommands.hpp>

#include <libproc.h>
#include <unistd.h>

#include <algorithm>
#include <cstdint>
#include <format>
#include <string_view>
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
    // Copies, each in a place of its own, by which the picture knows that the stop is another one.
    auto route = client::kRoute;
    for (auto& stop : route) {
        table += row(stop.name, stop, Way::Stands, parts);
    }
    // Much is kept from picture to picture, and whoever stands still asks for none of it anew.
    auto town = *std::ranges::find(client::kRoute, std::string_view{"town"}, &client::RouteStop::name);
    return table + row("walking in a town", town, Way::Walks, parts);
}

std::string RouteWork::row(const char* name, client::RouteStop& stop, Way way, client::FrameParts parts) {
    // In one picture, of a person who walks at 1.4 m a second and turns by 30 degrees in it.
    constexpr float kTurns = 30.0F / 90.0F;
    constexpr float kMetres = 1.4F / 90.0F;
    std::vector<double> thousands;
    for (int i = 0; i < kPicturesBefore + kPictures; ++i) {
        @autoreleasepool {
            if (way == Way::Walks) {
                stop.z += kMetres;
                stop.yaw += kTurns;
            }
            id<MTLCommandBuffer> commands = [queue_ commandBuffer];
            const auto before = instructions();
            picture_.encode(commands, stop, parts, shown_at_ += kFrameSeconds);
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
        picture_.encode(counted(commands, work), stop, parts, shown_at_ += kFrameSeconds);
        [commands commit];
        [commands waitUntilCompleted];
    }
    return std::format("{},{:.0f},{},{},{}\n", name, client::FrameTally::percentile(thousands, 0.5), work.draws,
                       work.triangles, work.bytes);
}

}  // namespace vw::frame_times
