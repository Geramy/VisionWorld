#include <VWFrameTimes/Graphics/OrderTrial.hpp>

#include <VWClient/Performance/RoutePicture.hpp>
#include <VWClientCore/Timing/FrameTally.hpp>

#include <array>
#include <format>
#include <string_view>
#include <vector>

namespace vw::frame_times {

/// Trial: the orders of drawing in turns, in one picture with the same memory.
std::string OrderTrial::run(id<MTLDevice> device, id<MTLLibrary> library, NSURL* resources, client::EyeTargets::Size size,
                            int turns, NSURL* folder) {
    constexpr std::size_t kOrders = 4;
    constexpr double kStep = 1.0 / 90.0;
    id<MTLCommandQueue> queue = [device newCommandQueue];
    client::RoutePicture picture{device, library, resources, size};
    std::string table = "view order least quarter middle three-quarters ms, pixels changed\n";
    for (const auto& stop : client::kRoute) {
        const std::string_view name{stop.name};
        if (name != "far land" && name != "far hills" && name != "crowd" && name != "full view" && name != "town") {
            continue;
        }
        double at = 0.0;
        const auto draw = [&](std::size_t order, int times, double step) {
            @autoreleasepool {
                client::trial_order = static_cast<int>(order);
                id<MTLCommandBuffer> commands = [queue commandBuffer];
                for (int i = 0; i < times; ++i) {
                    picture.encode(commands, stop, client::FrameParts::all(), at += step);
                }
                [commands commit];
                return commands;
            }
        };
        for (int i = 0; i < 120; ++i) {
            [draw(0, 1, kStep) waitUntilCompleted];
        }
        std::array<std::vector<std::uint8_t>, kOrders> pixels;
        for (std::size_t order = 0; order < kOrders; ++order) {
            [draw(order, 1, 0.0) waitUntilCompleted];
            pixels[order] = picture.targets().read(queue);
            if (folder != nil) {
                picture.targets().save(queue, [folder URLByAppendingPathComponent:[NSString stringWithFormat:@"%s-%d.png", stop.name, static_cast<int>(order)]]);
            }
        }
        std::array<std::vector<double>, kOrders> times;
        for (int turn = 0; turn < turns; ++turn) {
            std::array<std::array<id<MTLCommandBuffer>, 2>, kOrders> sent;
            for (std::size_t i = 0; i < kOrders; ++i) {
                const auto order = (i + static_cast<std::size_t>(turn)) % kOrders;
                for (auto& one : sent[order]) {
                    one = draw(order, 8, 0.0);
                }
            }
            for (std::size_t order = 0; order < kOrders; ++order) {
                [sent[order][0] waitUntilCompleted];
                [sent[order][1] waitUntilCompleted];
                times[order].push_back((sent[order][1].GPUEndTime - sent[order][1].GPUStartTime) * 1000.0 / 8);
            }
        }
        for (std::size_t order = 0; order < kOrders; ++order) {
            std::size_t changed = 0;
            std::size_t clearly = 0;
            for (std::size_t i = 0; i < pixels[0].size(); i += 4) {
                int most = 0;
                for (std::size_t c = 0; c < 3; ++c) {
                    most = std::max(most, std::abs(int{pixels[0][i + c]} - int{pixels[order][i + c]}));
                }
                changed += most > 0 ? 1 : 0;
                clearly += most > 8 ? 1 : 0;
            }
            using client::FrameTally;
            table += std::format("{:10} {} {:.3f} {:.3f} {:.3f} {:.3f}  {} {}\n", name, order, FrameTally::percentile(times[order], 0.0),
                                 FrameTally::percentile(times[order], 0.25), FrameTally::percentile(times[order], 0.5),
                                 FrameTally::percentile(times[order], 0.75), changed, clearly);
        }
    }
    return table;
}

}  // namespace vw::frame_times
