#include <VWFrameTimes/Race/ShaderRace.hpp>

#include <VWClientCore/Timing/FrameTally.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <tuple>

namespace vw::frame_times {
namespace {

using client::FrameParts;
using client::FrameTally;
using client::RoutePicture;
using client::RouteStop;

constexpr int kAllowedDifference = 2;

/// How one version compares with the version of now.
struct Score {
    std::vector<double> times;
    /// Each time divided by that of the version of now in the same round.
    std::vector<double> shares;

    [[nodiscard]] double change() const { return (FrameTally::percentile(shares, 0.5) - 1.0) * 100.0; }
};

}  // namespace

ShaderRace::ShaderRace(id<MTLDevice> device, NSURL* resources, RoutePicture::Size size,
                       const std::vector<Entry>& entries)
    : queue_([device newCommandQueue]) {
    const auto add = [&](const std::string& name, id<MTLLibrary> library) {
        runners_.push_back({name, std::make_unique<RoutePicture>(device, library, resources, size)});
    };
    add(entries.front().name, entries.front().library);
    add("noise", entries.front().library);
    for (std::size_t i = 1; i < entries.size(); ++i) {
        add(entries[i].name, entries[i].library);
    }
}

double ShaderRace::time(const Runner& runner, const RouteStop& stop, FrameParts parts) const {
    constexpr int kPictures = 4;
    id<MTLCommandBuffer> commands = [queue_ commandBuffer];
    for (int i = 0; i < kPictures; ++i) {
        runner.picture->encode(commands, stop, parts);
    }
    [commands commit];
    [commands waitUntilCompleted];
    return (commands.GPUEndTime - commands.GPUStartTime) * 1000.0 / kPictures;
}

int ShaderRace::difference(const Runner& runner, const RouteStop& stop) const {
    const auto pixels = [&](const Runner& who) {
        id<MTLCommandBuffer> commands = [queue_ commandBuffer];
        who.picture->encode(commands, stop, FrameParts::all());
        [commands commit];
        return who.picture->read(queue_);
    };
    const auto now = pixels(runners_.front());
    const auto then = pixels(runner);
    int largest = 0;
    for (std::size_t i = 0; i < now.size(); ++i) {
        largest = std::max(largest, std::abs(static_cast<int>(now[i]) - static_cast<int>(then[i])));
    }
    return largest;
}

std::string ShaderRace::run(int rounds, FrameParts parts) {
    const auto count = runners_.size();
    std::vector<std::array<Score, client::kRoute.size()>> scores(count);
    // The first whole picture of a program is a little different from all later ones.
    for (const auto& runner : runners_) {
        std::ignore = time(runner, client::kRoute.front(), FrameParts::all());
    }
    for (int round = 0; round < rounds; ++round) {
        for (std::size_t stop = 0; stop < client::kRoute.size(); ++stop) {
            // Wakes the chip up, so that the first one has no disadvantage.
            std::ignore = time(runners_.front(), client::kRoute[stop], parts);
            std::vector<double> times(count);
            for (std::size_t i = 0; i < count; ++i) {
                const auto who = (i + static_cast<std::size_t>(round)) % count;
                times[who] = time(runners_[who], client::kRoute[stop], parts);
            }
            for (std::size_t who = 0; who < count; ++who) {
                scores[who][stop].times.push_back(times[who]);
                scores[who][stop].shares.push_back(times[who] / times[0]);
            }
        }
    }

    std::string table;
    std::array<char, 160> text{};
    const auto write = [&](const char* format, auto... values) {
        std::snprintf(text.data(), text.size(), format, values...);
        table += text.data();
    };
    write("%-12s %-12s %9s %9s %9s %8s\n", "view", "version", "shortest", "usual", "change", "picture");
    std::vector<double> sums(count);
    std::vector<double> worst(count, -100.0);
    std::vector<int> differences(count);
    double noise = 0.0;
    for (std::size_t stop = 0; stop < client::kRoute.size(); ++stop) {
        for (std::size_t who = 0; who < count; ++who) {
            const auto& score = scores[who][stop];
            const auto apart = who < 2 ? 0 : difference(runners_[who], client::kRoute[stop]);
            sums[who] += score.change() / static_cast<double>(client::kRoute.size());
            worst[who] = std::max(worst[who], score.change());
            differences[who] = std::max(differences[who], apart);
            if (who == 1) {
                noise = std::max(noise, std::abs(score.change()));
            }
            write("%-12s %-12s %9.3f %9.3f %+7.1f %% %8d\n", client::kRoute[stop].name,
                  runners_[who].name.c_str(), FrameTally::percentile(score.times, 0.0),
                  FrameTally::percentile(score.times, 0.5), score.change(), apart);
        }
    }
    write("\nNoise: up to %.1f %%\n", noise);
    for (std::size_t who = 2; who < count; ++who) {
        const bool is_faster = sums[who] < -noise && worst[who] <= noise;
        const bool is_alike = differences[who] <= kAllowedDifference;
        write("%-12s %+6.1f %% on average, %+6.1f %% at worst, %d of 255 apart: %s\n",
              runners_[who].name.c_str(), sums[who], worst[who], differences[who],
              !is_faster ? "not faster" : is_alike ? "BETTER" : "faster, but looks different");
    }
    return table;
}

}  // namespace vw::frame_times
