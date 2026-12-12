#include <VWBot/Crowd/Crowd.hpp>

#include <VWBot/Weather/SkyCheck.hpp>
#include <VWShared/Core/StopSignal.hpp>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <string>
#include <thread>

namespace vw::bot {
namespace {

using Clock = std::chrono::steady_clock;

constexpr std::uint16_t kStepsPerSecond = 30;
constexpr std::chrono::seconds kConnectTimeout{5};

}  // namespace

Crowd::Crowd(const BotOptions& options) : options_(options) {
    for (std::uint32_t number = 0; number < options_.count; ++number) {
        auto behaviour = AnyBehaviour::named(options_.behaviour, number);
        bots_.emplace_back(
            net::SocketTransport::connect(options_.host, options_.port, kConnectTimeout),
            net::SocketTransport::kServer, "Bot " + std::to_string(number + 1),
            std::move(behaviour), Clock::now());
        // Those already connected keep playing while the rest arrive.
        step();
    }
}

void Crowd::run() {
    const auto ends_at = Clock::now() + std::chrono::seconds{options_.seconds};
    TickClock clock{kStepsPerSecond, Clock::now()};
    while (!StopSignal::received() && (options_.seconds == 0 || Clock::now() < ends_at)) {
        std::this_thread::sleep_until(clock.next_step_at());
        if (clock.take_due_steps(Clock::now()) > 0) {
            step();
        }
    }
    for (auto& bot : bots_) {
        bot.leave();
        bot.transport().flush();
    }
}

void Crowd::step() {
    for (auto& bot : bots_) {
        // Not one time for all: a bot learns the server's time from when things come.
        bot.step(Clock::now());
        bot.transport().flush();
    }
}

bool Crowd::report() const {
    // Travellers may have lost sight of the first before the last arrives.
    const auto others_expected =
        options_.behaviour == "travel"
            ? std::size_t{0}
            : std::min(bots_.size() - 1, packets::VWAvatarsPacket::kMaxInView);
    const auto now = Clock::now();
    const auto first_sky = bots_.front().client().weather_at(now);
    std::size_t content = 0;
    for (const auto& bot : bots_) {
        auto report = bot.report();
        report.land.differences =
            LandCheck::count_differences(bot.client().land(), bots_.front().client().land());
        report.sky_metres_apart =
            SkyCheck::metres_apart(first_sky, bot.client().weather_at(now));
        const auto problem = report.problem(others_expected);
        content += problem ? 0 : 1;
        const auto seconds = std::max(report.seconds_in_world, 0.001);
        std::printf("%-8s %-4s %5.1f s  %6.1f updates/s  %3zu others seen, %4.1f ticks old  "
                    "%5.1f kB/s  %3zu land  sky %.2f m off  "
                    "%u corrections%s%s\n",
                    report.name.c_str(), problem ? "FAIL" : "ok", report.seconds_in_world,
                    static_cast<double>(report.updates) / seconds, report.most_others_seen,
                    report.average_age_ticks,
                    static_cast<double>(report.received_bytes) / seconds / 1000.0,
                    report.land.chunks, report.sky_metres_apart, report.corrections,
                    problem ? "  - " : "",
                    problem ? problem->c_str() : "");
    }
    std::printf("%zu of %zu bots ok\n", content, bots_.size());
    return content == bots_.size();
}

}  // namespace vw::bot
