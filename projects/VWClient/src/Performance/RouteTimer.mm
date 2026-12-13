#include <VWClient/Performance/RouteTimer.hpp>

#include <VWClientCore/Timing/FrameTally.hpp>

#import <QuartzCore/QuartzCore.h>

#include <algorithm>
#include <array>
#include <cstdio>
#include <map>
#include <utility>

namespace vw::client {
namespace {

struct Choice {
    const char* name;
    FrameParts parts;
};

constexpr auto kAll = FrameParts::all();
constexpr std::array kChoices{
    Choice{"everything", kAll},
    Choice{"nothing", FrameParts::none()},
    Choice{"no land", kAll.without(FramePart::Land)},
    Choice{"even ground", kAll.without(FramePart::GroundPictures)},
    Choice{"worked-out ground", kAll.without(FramePart::KeptGround)},
    Choice{"one land shader", kAll.without(FramePart::SoftLand)},
    Choice{"no people", kAll.without(FramePart::People)},
    Choice{"no sky", kAll.without(FramePart::Sky)},
    Choice{"no clouds", kAll.without(FramePart::Clouds)},
    Choice{"no water", kAll.without(FramePart::Water)},
    Choice{"no dark edges", kAll.without(FramePart::DarkEdges)},
    Choice{"no names", kAll.without(FramePart::Names)},
    Choice{"no hud", kAll.without(FramePart::Hud)},
    Choice{"no things", kAll.without(FramePart::Things)},
};

std::string line(const std::string& stop, const std::string& choice, const RouteTimer::Times& times) {
    std::array<char, 96> text{};
    std::snprintf(text.data(), text.size(), "%-10s %-14s %7.3f %7.3f %7.3f %7.3f\n", stop.c_str(), choice.c_str(),
                  FrameTally::percentile(times.gpu, 0.0), FrameTally::percentile(times.gpu, 0.5),
                  FrameTally::percentile(times.cpu, 0.0), FrameTally::percentile(times.cpu, 0.5));
    return text.data();
}

}  // namespace

RouteTimer::RouteTimer(id<MTLDevice> device, id<MTLLibrary> library, NSURL* resources,
                       RoutePicture::Size size)
    : queue_([device newCommandQueue]),
      picture_(device, library, resources, size) {}

std::string RouteTimer::run(Effort effort) {
    constexpr double kFrameSeconds = 1.0 / 90.0;
    double shown_at = 0.0;
    std::map<std::pair<std::size_t, std::size_t>, Times> times;
    for (int turn = 0; turn < effort.turns; ++turn) {
        for (std::size_t stop = 0; stop < kRoute.size(); ++stop) {
            if (!effort.stop.empty() && effort.stop != kRoute[stop].name) {
                continue;
            }
            for (std::size_t choice = 0; choice < kChoices.size(); ++choice) {
                measure(effort.pictures, times[{stop, choice}], [&](id<MTLCommandBuffer> commands) {
                    picture_.encode(commands, kRoute[stop], kChoices[choice].parts, shown_at += kFrameSeconds);
                });
            }
        }
    }
    std::string table = "view       drawn           graphics chip   processor\n";
    for (const auto& [place, values] : times) {
        std::string stop{kRoute[place.first].name};
        std::string choice{kChoices[place.second].name};
        std::ranges::replace(stop, ' ', '_');
        std::ranges::replace(choice, ' ', '_');
        table += line(stop, choice, values);
    }
    return table;
}

template <typename Encode>
void RouteTimer::measure(int pictures, Times& times, const Encode& encode) const {
    // Long enough for the chip to reach its full speed and for the gaps between not to count.
    constexpr int kPerBuffer = 4;
    // What is made only once after a jump to another place, such as all clouds, is not what a picture costs.
    id<MTLCommandBuffer> first = [queue_ commandBuffer];
    encode(first);
    [first commit];
    NSMutableArray<id<MTLCommandBuffer>>* sent = [NSMutableArray array];
    for (int i = 0; i < pictures; i += kPerBuffer) {
        id<MTLCommandBuffer> commands = [queue_ commandBuffer];
        const auto started_at = CACurrentMediaTime();
        for (int k = 0; k < kPerBuffer; ++k) {
            encode(commands);
        }
        times.cpu.push_back((CACurrentMediaTime() - started_at) * 1000.0 / kPerBuffer);
        [commands commit];
        [sent addObject:commands];
    }
    for (id<MTLCommandBuffer> commands in sent) {
        [commands waitUntilCompleted];
        times.gpu.push_back((commands.GPUEndTime - commands.GPUStartTime) * 1000.0 / kPerBuffer);
    }
}

}  // namespace vw::client
