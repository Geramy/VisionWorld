#include <VWFrameTimes/Shaders/ShaderReport.hpp>

#include <VWClient/Performance/RoutePicture.hpp>
#include <VWFrameTimes/Shaders/CommandRecorder.hpp>
#include <VWFrameTimes/Shaders/ShaderFacts.hpp>
#include <VWFrameTimes/Shaders/ShaderTimes.hpp>

#include <array>
#include <format>
#include <memory>

namespace vw::frame_times {
namespace {

using client::RouteStop;

constexpr auto kLand = RouteStop::Land::ServerAndFar;

/// As a player has them: on land of the server, with far land behind it.
constexpr std::array kViews{
    RouteStop{.name = "open land", .x = 0, .z = 0, .yaw = 180, .pitch = -8, .people = 20, .is_walking = true, .land = kLand},
    RouteStop{.name = "crowd", .x = 0, .z = 0, .yaw = 0, .pitch = -8, .people = 100, .is_walking = true, .land = kLand},
    RouteStop{.name = "town", .x = 0, .z = 0, .yaw = 180, .pitch = -8, .people = 20, .is_walking = true, .land = kLand,
              .is_built_up = true},
    RouteStop{.name = "face", .x = 0, .z = 0, .yaw = 0, .pitch = 0, .people = 0, .is_walking = false, .land = kLand,
              .face_metres = 0.45F},
    RouteStop{.name = "shore", .x = 60, .z = 0, .yaw = -90, .pitch = -15, .people = 20, .is_walking = true, .land = kLand},
    RouteStop{.name = "large map", .x = 0, .z = 0, .yaw = 180, .pitch = -8, .people = 20, .is_walking = true,
              .has_hud = true, .has_large_map = true, .land = kLand, .has_waypoints = true},
};

}  // namespace

ShaderReport::ShaderReport(id<MTLDevice> device, id<MTLLibrary> library, NSURL* resources, client::EyeTargets::Size size)
    : device_(device), library_(library), resources_(resources), size_(size) {}

std::string ShaderReport::facts() const {
    auto& book = PipelineBook::open(device_, library_);
    const client::RoutePicture picture{device_, library_, resources_, size_};
    book.complete();
    return ShaderFacts::table(device_, book);
}

std::string ShaderReport::run(int turns, const std::string& only, bool is_whole) const {
    constexpr double kFrameSeconds = 1.0 / 90.0;
    constexpr int kPicturesBefore = 120;
    const auto& book = PipelineBook::open(device_, library_);
    CommandRecorder::watch(device_);
    id<MTLCommandQueue> queue = [device_ newCommandQueue];
    auto picture = std::make_unique<client::RoutePicture>(device_, library_, resources_, size_);
    const ShaderTimes times{device_};
    std::string table =
        "view,shader,draws,corners,seen pixels,covered pixels,ms for 1M pixels,spread,ms for 1M even pixels,ms for 1M corners,"
        "look ms,without ms,picture ms\n";
    double shown_at = 0.0;
    for (const auto& view : kViews) {
        if (!only.empty() && only != view.name) {
            continue;
        }
        const auto draw = [&] {
            @autoreleasepool {
                id<MTLCommandBuffer> commands = [queue commandBuffer];
                picture->encode(commands, view, client::FrameParts::all(), shown_at += kFrameSeconds);
                [commands commit];
                [commands waitUntilCompleted];
            }
        };
        for (int i = 0; i < kPicturesBefore; ++i) {
            draw();
        }
        CommandRecorder::start();
        draw();
        const Replay replay{device_, book, CommandRecorder::stop()};
        std::vector<ShaderTimes::Row> rows;
        @autoreleasepool {
            rows = is_whole ? std::vector{times.measure_whole(view.name, replay, turns)}
                            : times.measure(view.name, replay, turns);
        }
        for (const auto& row : rows) {
            table += std::format("{},\"{}\",{},{},{:.0f},{:.0f},{:.4f},{:.4f},{:.4f},{:.4f},{:.4f},{:.4f},{:.4f}\n", row.view,
                                 row.shader, row.draws, row.corners, row.seen_pixels, row.covered_pixels,
                                 row.for_million_pixels, row.spread, row.for_million_even, row.for_million_corners, row.look, row.without,
                                 row.whole);
        }
    }
    return table;
}

}  // namespace vw::frame_times
