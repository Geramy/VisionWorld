#pragma once

#include <VWBot/App/BotOptions.hpp>
#include <VWBot/Crowd/Bot.hpp>
#include <VWBot/Crowd/CrowdReport.hpp>
#include <VWBot/Crowd/PictureLog.hpp>
#include <VWBot/Weather/SkyCheck.hpp>
#include <VWShared/Core/StopSignal.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <list>
#include <thread>
#include <vector>

namespace vw::bot {

/// Several bots visiting one server, each over its own connection.
template <typename Transport>
class Crowd {
public:
    /// Connects every bot with a call of `connect()`, which may throw
    /// std::runtime_error.
    template <typename Connect>
    Crowd(const BotOptions& options, Connect&& connect) : options_(options) {
        for (std::uint32_t number = 0; number < options_.count; ++number) {
            auto behaviour = AnyBehaviour::named(options_.behaviour, number);
            const auto look = options_.look_of(number);
            bots_.emplace_back(PictureLog{connect(), made_}, Transport::kServer,
                               options_.name_of(number), std::move(behaviour), Clock::now(),
                               FriendMaker{options_.agree_after},
                               SmallTalk{options_.answer_after},
                               // Those who show how they look stand still.
                               look ? HandActor{} : HandActor::named(options_.hands, number),
                               options_.echo_after, Dresser{look});
            // Those already connected keep playing while the rest arrive.
            step();
        }
    }

    /// Runs until the time is up or the program is asked to stop, then leaves.
    void run() {
        const auto ends_at = Clock::now() + std::chrono::seconds{options_.seconds};
        TickClock clock{kStepsPerSecond, Clock::now()};
        while (!StopSignal::received() && (options_.seconds == 0 || Clock::now() < ends_at)) {
            std::this_thread::sleep_until(clock.next_step_at());
            if (clock.take_due_steps(Clock::now()) > 0) {
                step();
            }
            if (!has_told_places_ && Clock::now() - started_at_ > kSettled) {
                has_told_places_ = true;
                tell_places();
            }
        }
        for (auto& bot : bots_) {
            bot.leave();
            bot.transport().flush();
        }
    }

    /// Prints what happened. True when every bot had the visit it should have had.
    [[nodiscard]] bool report() const {
        const auto now = Clock::now();
        const auto& first = bots_.front().client();
        const auto first_sky = first.weather_at(now);
        std::vector<BotReport> reports;
        for (const auto& bot : bots_) {
            auto& report = reports.emplace_back(bot.report());
            report.land.differences =
                LandCheck::count_differences(bot.client().land(), first.land());
            report.sky_metres_apart =
                SkyCheck::metres_apart(first_sky, bot.client().weather_at(now));
            report.pictures_made = bot.first_tick() ? made_.count_since(*bot.first_tick()) : 0;
            report.min_update_share = options_.min_updates_percent / 100.0;
        }
        std::printf("The server made %llu pictures\n",
                    static_cast<unsigned long long>(made_.count()));
        // Travellers may have lost sight of the first before the last arrives.
        return CrowdReport::print(
            reports, options_.behaviour == "travel"
                         ? 0
                         : std::min(bots_.size() - 1, packets::VWAvatarsPacket::kMaxInView));
    }

private:
    using Clock = std::chrono::steady_clock;
    /// Everybody is where they want to be by then.
    static constexpr std::chrono::seconds kSettled{60};
    static constexpr std::uint16_t kStepsPerSecond = 30;

    void step() {
        for (auto& bot : bots_) {
            bot.step(&Clock::now);
            bot.transport().flush();
        }
    }

    void tell_places() {
        for (const auto& bot : bots_) {
            const auto& client = bot.client();
            if (!client.is_joined()) {
                continue;
            }
            const auto at = bot.from_middle();
            const auto look = client.known().looks.of(client.player());
            std::printf("%s (%s) is %.1f m from its middle, %.1f east and %.1f south, %.2f m up\n", bot.name().c_str(),
                        look ? Showcase::name(*look).c_str() : "guest", std::hypot(at.x(), at.z()), at.x(), at.z(),
                        height_of(client.own()->position()));
        }
        std::fflush(stdout);
    }

    const Clock::time_point started_at_ = Clock::now();
    bool has_told_places_ = false;
    BotOptions options_;
    MadePictures made_;
    std::list<Bot<PictureLog<Transport>>> bots_;
};

}  // namespace vw::bot
