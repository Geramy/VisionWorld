#include <VWFrameTimes/Race/ShaderRace.hpp>

#include <VWClient/Performance/ChipTimer.hpp>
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

/// Milliseconds for one picture, again and again.
struct Times {
    std::vector<double> all;

    [[nodiscard]] double shortest() const { return FrameTally::percentile(all, 0.0); }
    [[nodiscard]] double usual() const { return FrameTally::percentile(all, 0.5); }
    /// In percent. The chip changes its clock from picture to picture, so only the shortest
    /// times were surely taken at the same one.
    [[nodiscard]] double change_from(const Times& now) const { return (shortest() / now.shortest() - 1.0) * 100.0; }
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
    return client::chip_ms(queue_, 4, [&](id<MTLCommandBuffer> commands) {
        runner.picture->encode(commands, stop, parts);
    });
}

std::vector<int> ShaderRace::differences(const RouteStop& stop) const {
    const auto pixels = [&](const Runner& who) {
        id<MTLCommandBuffer> commands = [queue_ commandBuffer];
        who.picture->encode(commands, stop, FrameParts::all());
        [commands commit];
        return who.picture->targets().read(queue_);
    };
    const auto now = pixels(runners_.front());
    std::vector<int> largest(1);
    for (std::size_t who = 1; who < runners_.size(); ++who) {
        const auto then = pixels(runners_[who]);
        auto& most = largest.emplace_back(0);
        for (std::size_t i = 0; i < now.size(); ++i) {
            most = std::max(most, std::abs(static_cast<int>(now[i]) - static_cast<int>(then[i])));
        }
    }
    return largest;
}

std::string ShaderRace::run(int rounds, FrameParts parts) {
    const auto count = runners_.size();
    std::vector<std::array<Times, client::kRoute.size()>> times(count);
    // Before the race, as people move a little with every picture, and then not all versions
    // have drawn the same number of them.
    std::ignore = differences(client::kRoute.front());
    std::vector<std::vector<int>> apart;
    for (const auto& stop : client::kRoute) {
        apart.push_back(differences(stop));
    }
    // The first whole picture of a program is a little different from all later ones.
    for (const auto& runner : runners_) {
        std::ignore = time(runner, client::kRoute.front(), FrameParts::all());
    }
    for (int round = 0; round < rounds; ++round) {
        for (std::size_t stop = 0; stop < client::kRoute.size(); ++stop) {
            // Wakes the chip up, so that the first one has no disadvantage.
            std::ignore = time(runners_.front(), client::kRoute[stop], parts);
            for (std::size_t i = 0; i < count; ++i) {
                const auto who = (i + static_cast<std::size_t>(round)) % count;
                times[who][stop].all.push_back(time(runners_[who], client::kRoute[stop], parts));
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
    std::vector<int> most_apart(count);
    double noise = 0.0;
    for (std::size_t stop = 0; stop < client::kRoute.size(); ++stop) {
        for (std::size_t who = 0; who < count; ++who) {
            const auto& here = times[who][stop];
            const auto change = here.change_from(times[0][stop]);
            sums[who] += change / static_cast<double>(client::kRoute.size());
            worst[who] = std::max(worst[who], change);
            most_apart[who] = std::max(most_apart[who], apart[stop][who]);
            if (who == 1) {
                noise = std::max(noise, std::abs(change));
            }
            write("%-12s %-12s %9.3f %9.3f %+7.1f %% %8d\n", client::kRoute[stop].name,
                  runners_[who].name.c_str(), here.shortest(), here.usual(), change, apart[stop][who]);
        }
    }
    write("\nNoise: up to %.1f %%\n", noise);
    for (std::size_t who = 2; who < count; ++who) {
        const bool is_faster = sums[who] < -noise && worst[who] <= noise;
        const bool is_alike = most_apart[who] <= kAllowedDifference;
        write("%-12s %+6.1f %% on average, %+6.1f %% at worst, %d of 255 apart: %s\n",
              runners_[who].name.c_str(), sums[who], worst[who], most_apart[who],
              !is_faster ? "not faster" : is_alike ? "BETTER" : "faster, but looks different");
    }
    return table;
}

}  // namespace vw::frame_times
