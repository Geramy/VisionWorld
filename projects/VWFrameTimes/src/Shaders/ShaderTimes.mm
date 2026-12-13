#include <VWFrameTimes/Shaders/ShaderTimes.hpp>

#include <VWClientCore/Timing/FrameTally.hpp>

#include <algorithm>
#include <cmath>
#include <tuple>

namespace vw::frame_times {
namespace {

using client::FrameTally;
using Look = Replay::Look;

constexpr double kMillion = 1e6;
/// Pictures in one go, so that starting does not count.
constexpr int kInARow = 4;

/// Other programs only make a time longer, so this is the middle of the faster half.
double middle(const std::vector<double>& times) { return FrameTally::percentile(times, 0.25); }

}  // namespace

ShaderTimes::ShaderTimes(id<MTLDevice> device)
    : queue_([device newCommandQueueWithMaxCommandBufferCount:256]),
      count_([device newBufferWithLength:sizeof(std::uint64_t) options:MTLResourceStorageModeShared]) {}

double ShaderTimes::pixels(const Encode& encode) const {
    *static_cast<std::uint64_t*>(count_.contents) = 0;
    id<MTLCommandBuffer> commands = [queue_ commandBuffer];
    encode(commands);
    [commands commit];
    [commands waitUntilCompleted];
    return static_cast<double>(*static_cast<const std::uint64_t*>(count_.contents));
}

std::vector<std::vector<double>> ShaderTimes::race(const std::vector<Encode>& pictures, int turns, int in_a_row) const {
    std::vector<std::vector<double>> times(pictures.size());
    // The first turn only wakes the chip up.
    for (int turn = -1; turn < turns; ++turn) {
        std::vector<id<MTLCommandBuffer>> sent;
        const auto send = [&](const Encode& picture) {
            @autoreleasepool {
                id<MTLCommandBuffer> commands = [queue_ commandBuffer];
                for (int i = 0; i < in_a_row; ++i) {
                    picture(commands);
                }
                [commands enqueue];
                sent.push_back(commands);
            }
        };
        send(pictures.back());
        for (const auto& picture : pictures) {
            send(picture);
        }
        // All at once, so that the chip never waits and each ends right before the next one begins.
        for (id<MTLCommandBuffer> commands : sent) {
            [commands commit];
        }
        for (std::size_t i = 1; i < sent.size(); ++i) {
            [sent[i] waitUntilCompleted];
            if (turn >= 0) {
                times[i - 1].push_back((sent[i].GPUEndTime - sent[i - 1].GPUEndTime) * 1000.0 / in_a_row);
            }
        }
    }
    return times;
}

ShaderTimes::Row ShaderTimes::measure_whole(const std::string& view, const Replay& picture, int turns) const {
    const auto draw = [&picture](Look look) -> Encode {
        return [&picture, look](auto commands) { picture.encode(commands, [look](const auto&) { return look; }); };
    };
    const auto times = race({draw(Look::Usual), draw(Look::Painted)}, turns, kInARow);
    const auto whole = middle(times[0]);
    return {.view = view,
            .shader = "(whole)",
            .spread = FrameTally::percentile(times[0], 0.5) - FrameTally::percentile(times[0], 0.1),
            .look = whole - middle(times[1]),
            .whole = whole};
}

std::vector<ShaderTimes::Row> ShaderTimes::measure(const std::string& view, const Replay& picture, int turns) const {
    const auto works = picture.works();
    const auto all = [](Look look) { return [look](const auto&) { return look; }; };
    std::vector<Encode> pictures{[&](auto commands) { picture.encode(commands, all(Look::Usual)); },
                                 [&](auto commands) { picture.encode(commands, all(Look::Painted)); }};
    for (const auto& work : works) {
        const auto but = [&picture, entry = work.entry](Look own) -> Encode {
            return [&picture, entry, own](auto commands) {
                picture.encode(commands, [&](const auto& other) { return &other == entry ? own : Look::Usual; });
            };
        };
        pictures.push_back(but(Look::Painted));
        pictures.push_back(but(Look::LeftOut));
    }
    const auto times = race(pictures, turns, kInARow);
    const auto whole = middle(times[0]);
    const auto painted = middle(times[1]);

    std::vector<Row> rows{{.view = view, .shader = "(whole)", .look = whole - painted, .whole = whole}};
    for (std::size_t i = 0; i < works.size(); ++i) {
        const auto& [entry, corners, draws] = works[i];
        Row row{.view = view, .shader = entry->name, .draws = draws, .corners = corners, .whole = whole};
        const auto* own = &times[2 + 2 * i];
        row.look = entry->drawing == nil ? 0.0 : whole - middle(own[0]);
        row.without = whole - middle(own[1]);
        if (entry->drawing != nil) {
            std::ignore = pixels([&](auto commands) { picture.encode(commands, all(Look::Usual)); });
            row.seen_pixels = pixels([&](auto commands) { picture.encode_seen(commands, *entry, count_); });
            row.covered_pixels = pixels([&](auto commands) { picture.encode_covered(commands, *entry, count_); });
        }
        // Enough of it that the start and end of a pass do not matter.
        constexpr double kEnoughPixels = 3e7;
        constexpr double kEnoughCorners = 1e7;
        constexpr int kMostTimes = 400;
        const auto times_over = [](double enough, double once) {
            return static_cast<int>(std::clamp(std::ceil(enough / std::max(once, 1.0)), 1.0, static_cast<double>(kMostTimes)));
        };
        const auto for_pixels = times_over(kEnoughPixels, row.covered_pixels);
        const auto for_corners = times_over(kEnoughCorners, static_cast<double>(corners));
        const auto look = entry->drawing == nil ? Look::Usual : Look::OnlyCorners;
        const auto alone = race({[&](auto commands) { picture.encode_only(commands, *entry, look, for_corners); },
                                 [&](auto commands) { picture.encode_only(commands, *entry, Look::EveryPixel, for_pixels); },
                                 [&](auto commands) { picture.encode_only(commands, *entry, Look::EveryPixelEven, for_pixels); },
                                 [&](auto commands) { picture.encode_only(commands, *entry, Look::OnlyCorners, for_pixels); }},
                                turns, 1);
        if (corners > 0) {
            row.for_million_corners = middle(alone[0]) / (static_cast<double>(corners) * for_corners) * kMillion;
        }
        if (entry->drawing != nil && row.covered_pixels > 0) {
            const auto each = kMillion / (row.covered_pixels * for_pixels);
            row.for_million_pixels = (middle(alone[1]) - middle(alone[3])) * each;
            row.for_million_even = (middle(alone[2]) - middle(alone[3])) * each;
            row.spread = (FrameTally::percentile(alone[1], 0.5) - FrameTally::percentile(alone[1], 0.1)) * each;
        }
        rows.push_back(row);
    }
    return rows;
}

}  // namespace vw::frame_times
