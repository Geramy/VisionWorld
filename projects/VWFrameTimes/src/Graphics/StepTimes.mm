#include <VWFrameTimes/Graphics/StepTimes.hpp>

#include <VWClientCore/Timing/FrameTally.hpp>
#include <VWFrameTimes/Work/CountedCommands.hpp>

#include <algorithm>
#include <cstdlib>
#include <format>
#include <string_view>

namespace vw::frame_times {
namespace {

using client::GraphicsChoice;
using client::GraphicsKind;
using client::GraphicsStep;

constexpr double kFrameSeconds = 1.0 / 90.0;

struct Race {
    GraphicsKind kind;
    const char* name;
    /// Views of the route in which the kind shows most.
    std::vector<std::string_view> stops;
};

const std::vector<Race>& races() {
    static const std::vector<Race> kRaces{
        {GraphicsKind::People, "people", {"face", "crowd"}},
        {GraphicsKind::Ground, "ground", {"server land", "server feet", "server rock"}},
        {GraphicsKind::Sky, "sky", {"sky", "open land"}},
        {GraphicsKind::Water, "water", {"water", "server shore"}},
        {GraphicsKind::Shadows, "shadows", {"town"}},
        {GraphicsKind::Distance, "distance", {"crowd", "far hills", "face"}},
        {GraphicsKind::Sharpness, "sharpness", {"open land", "town"}}};
    return kRaces;
}

/// How many of a thousand pixels are clearly different, and by how much all are on average.
std::string difference(std::span<const std::uint8_t> a, std::span<const std::uint8_t> b) {
    constexpr std::size_t kBytesPerPixel = 4;
    constexpr int kClearly = 8;
    if (a.size() != b.size()) {
        return "       -       -";
    }
    std::size_t clear = 0;
    double sum = 0.0;
    for (std::size_t i = 0; i < a.size(); i += kBytesPerPixel) {
        int most = 0;
        for (std::size_t color = 0; color < 3; ++color) {
            const auto apart = std::abs(int{a[i + color]} - int{b[i + color]});
            most = std::max(most, apart);
            sum += apart;
        }
        clear += most >= kClearly ? 1 : 0;
    }
    const auto pixels = static_cast<double>(a.size() / kBytesPerPixel);
    return std::format("{:8.1f} {:7.2f}", 1000.0 * static_cast<double>(clear) / pixels, sum / (3.0 * pixels));
}

}  // namespace

std::string StepTimes::run(int turns, NSURL* folder) const {
    std::string table =
        "kind      view          step   best ms  usual ms  triangles    MB  pixels of 1000 changed, mean change\n";
    for (const auto& [kind, name, stops] : races()) {
        for (const auto& stop : client::kRoute) {
            if (std::ranges::find(stops, std::string_view{stop.name}) != stops.end()) {
                table += compare(kind, name, stop, turns, [folder URLByAppendingPathComponent:@(name)]);
            }
        }
    }
    return table;
}

std::string StepTimes::compare(GraphicsKind kind, const char* name, const client::RouteStop& stop, int turns,
                               NSURL* folder) const {
    [NSFileManager.defaultManager createDirectoryAtURL:folder withIntermediateDirectories:YES attributes:nil error:nil];
    std::vector<Entry> entries;
    for (int step = 0; step <= static_cast<int>(GraphicsChoice::finest(kind)); ++step) {
        @autoreleasepool {
            NSString* file = [NSString stringWithFormat:@"%s-%d.png", stop.name, step];
            entries.push_back(look_at(GraphicsChoice{}.with(kind, static_cast<GraphicsStep>(step)), stop,
                                      [folder URLByAppendingPathComponent:file]));
        }
    }
    for (int turn = 0; turn < turns; ++turn) {
        for (auto& entry : entries) {
            @autoreleasepool {
                time(entry, stop);
            }
        }
    }
    std::string table;
    const auto& usual = entries[static_cast<std::size_t>(GraphicsStep::Usual)];
    for (std::size_t step = 0; step < entries.size(); ++step) {
        const auto& entry = entries[step];
        table += std::format("{:9} {:13} {:4} {:9.3f} {:9.3f} {:10} {:5.0f} {}\n", name, stop.name, step,
                             client::FrameTally::percentile(entry.milliseconds, 0.0),
                             client::FrameTally::percentile(entry.milliseconds, 0.5), entry.triangles,
                             entry.megabytes, difference(entry.pixels, usual.pixels));
    }
    return table;
}

StepTimes::Entry StepTimes::look_at(const GraphicsChoice& choice, const client::RouteStop& stop, NSURL* file) const {
    constexpr double kMegabyte = 1e6;
    /// Until everything that follows slowly is there.
    constexpr int kPicturesBefore = 120;
    const auto before = queue_.device.currentAllocatedSize;
    const auto longer = [&](NSUInteger side) {
        return static_cast<NSUInteger>(static_cast<float>(side) * choice.screen_scale());
    };
    Entry entry{.picture = std::make_unique<client::RoutePicture>(
                    queue_.device, library_, resources_,
                    client::RoutePicture::Size{longer(size_.width), longer(size_.height)})};
    auto& picture = *entry.picture;
    picture.choose(choice);
    const auto draw = [&](const auto& with) {
        @autoreleasepool {
            id<MTLCommandBuffer> commands = [queue_ commandBuffer];
            picture.encode(with(commands), stop, client::FrameParts::all(), entry.shown_at += kFrameSeconds);
            [commands commit];
            [commands waitUntilCompleted];
        }
    };
    for (int i = 0; i < kPicturesBefore; ++i) {
        if (i == 1) {
            picture.wait_for_people();
        }
        draw([](id<MTLCommandBuffer> commands) { return commands; });
    }
    entry.megabytes = static_cast<double>(queue_.device.currentAllocatedSize - before) / kMegabyte;
    entry.pixels = picture.targets().read(queue_);
    if (file != nil) {
        picture.targets().save(queue_, file);
    }
    DrawnWork work;
    draw([&](id<MTLCommandBuffer> commands) { return counted(commands, work); });
    entry.triangles = work.triangles;
    return entry;
}

void StepTimes::time(Entry& entry, const client::RouteStop& stop) const {
    constexpr int kPerBuffer = 4;
    constexpr int kBuffers = 6;
    NSMutableArray<id<MTLCommandBuffer>>* sent = [NSMutableArray array];
    for (int i = 0; i < kBuffers; ++i) {
        id<MTLCommandBuffer> commands = [queue_ commandBuffer];
        for (int k = 0; k < kPerBuffer; ++k) {
            entry.picture->encode(commands, stop, client::FrameParts::all(), entry.shown_at += kFrameSeconds);
        }
        [commands commit];
        [sent addObject:commands];
    }
    for (id<MTLCommandBuffer> commands in sent) {
        [commands waitUntilCompleted];
        entry.milliseconds.push_back((commands.GPUEndTime - commands.GPUStartTime) * 1000.0 / kPerBuffer);
    }
}

}  // namespace vw::frame_times
