#include <VWClient/Performance/RouteTimer.hpp>

#include <VWClientCore/Timing/FrameTally.hpp>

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
    Choice{"no people", kAll.without(FramePart::People)},
    Choice{"no sky", kAll.without(FramePart::Sky)},
    Choice{"no clouds", kAll.without(FramePart::Clouds)},
    Choice{"no water", kAll.without(FramePart::Water)},
    Choice{"no dark edges", kAll.without(FramePart::DarkEdges)},
};

std::string line(const std::string& stop, const std::string& choice, const std::vector<double>& times) {
    std::array<char, 96> text{};
    std::snprintf(text.data(), text.size(), "%-10s %-14s %7.3f %7.3f\n", stop.c_str(), choice.c_str(),
                  FrameTally::percentile(times, 0.0), FrameTally::percentile(times, 0.5));
    return text.data();
}

}  // namespace

RouteTimer::RouteTimer(id<MTLDevice> device, id<MTLLibrary> library, NSURL* resources,
                       RoutePicture::Size size)
    : queue_([device newCommandQueue]),
      picture_(device, library, resources, size),
      yardstick_(device, library) {}

std::string RouteTimer::run(Effort effort) {
    std::map<std::pair<std::size_t, std::size_t>, std::vector<double>> times;
    std::vector<double> yardstick;
    for (int turn = 0; turn < effort.turns; ++turn) {
        for (std::size_t stop = 0; stop < kRoute.size(); ++stop) {
            measure(effort.pictures, yardstick,
                    [&](id<MTLCommandBuffer> commands) { yardstick_.encode(commands); });
            for (std::size_t choice = 0; choice < kChoices.size(); ++choice) {
                measure(effort.pictures, times[{stop, choice}], [&](id<MTLCommandBuffer> commands) {
                    picture_.encode(commands, kRoute[stop], kChoices[choice].parts);
                });
            }
        }
    }
    auto table = line("-", "yardstick", yardstick);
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
void RouteTimer::measure(int pictures, std::vector<double>& times, const Encode& encode) const {
    // Long enough for the chip to reach its full speed and for the gaps between not to count.
    constexpr int kPerBuffer = 4;
    NSMutableArray<id<MTLCommandBuffer>>* sent = [NSMutableArray array];
    for (int i = 0; i < pictures; i += kPerBuffer) {
        id<MTLCommandBuffer> commands = [queue_ commandBuffer];
        for (int k = 0; k < kPerBuffer; ++k) {
            encode(commands);
        }
        [commands commit];
        [sent addObject:commands];
    }
    for (id<MTLCommandBuffer> commands in sent) {
        [commands waitUntilCompleted];
        times.push_back((commands.GPUEndTime - commands.GPUStartTime) * 1000.0 / kPerBuffer);
    }
}

}  // namespace vw::client
