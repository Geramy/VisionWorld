#pragma once

#include "SpeedTowns.hpp"
#include "../Ownership/TrustingTransport.hpp"
#include "TimedStore.hpp"

#include <VWBot/Crowd/Bot.hpp>
#include <VWClientCore/Map/CitySurvey.hpp>
#include <VWServer/World/WorldServer.hpp>
#include <VWShared/Net/LoopbackNetwork.hpp>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <list>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace vw::bot {

/// A world with bots in one process, in real time. It measures how long the steps of the
/// world take, without those of the bots, and how long people wait for an answer.
template <typename Inner>
class LandLoad {
public:
    using Store = TimedStore<Inner>;
    using Transport = TrustingTransport<net::LoopbackTransport>;

    LandLoad(std::shared_ptr<Store> store, std::uint8_t bots, bool are_guests)
        : store_(store), world_(transport_, rules(), std::move(store)) {
        for (std::uint8_t number = 1; number <= bots; ++number) {
            bots_.emplace_back(
                Transport{network_.attach(PeerId{number}), are_guests ? std::uint8_t{0} : number},
                kServer, "Bot", AnyBehaviour::named("mixed", number), Clock::now());
        }
        // The land around them takes a while to arrive.
        pass(std::chrono::seconds{20});
        check_that_all_are_here();
        steps_.clear();
        static_cast<void>(store_->take_times());
    }

    /// The first `count` bots have their large map open from now on, over the far cities.
    void open_maps(std::uint32_t count) { open_maps_ = count; }

    /// So many of them paint one of their things each second from now on.
    void paint(std::uint32_t per_second) { paints_per_second_ = per_second; }

    /// Everybody walks. `changes_per_second` of them do something with their land.
    void walk(std::chrono::seconds time, std::uint32_t changes_per_second) {
        const auto ends_at = Clock::now() + time;
        for (std::uint32_t i = 0; Clock::now() < ends_at; ++i) {
            if (changes_per_second > 0 && i % (kStepsPerSecond / changes_per_second) == 0) {
                claim(1);
            }
            if (paints_per_second_ > 0 && i % (kStepsPerSecond / paints_per_second_) == 0) {
                paint_one(i);
            }
            look_at_maps(i);
            step();
        }
        check_that_all_are_here();
        report("walking");
    }

    /// Each claims a city after the one before has theirs, then `at_once` at the same time.
    void claim_cities(std::uint32_t one_by_one, std::uint32_t at_once) {
        for (std::uint32_t i = 0; i < one_by_one; ++i) {
            claim(1);
            wait_for_answers();
        }
        report("one claim after the other");
        claim(at_once);
        wait_for_answers();
        report("many claims at once");
    }

private:
    using Clock = std::chrono::steady_clock;
    using Milliseconds = std::chrono::duration<double, std::milli>;

    /// Who asked, and the number of the request.
    using Asked = std::pair<const void*, std::uint32_t>;

    static constexpr PeerId kServer{1000};
    static constexpr std::uint16_t kStepsPerSecond = 30;
    static constexpr std::uint32_t kMapMetres = 16'000;

    [[nodiscard]] static server::WorldRules rules() {
        server::WorldRules rules{.max_players = 300, .max_guests = 300, .connections_per_device = 0};
        rules.ownership.free_cities = {.per_person = 0, .per_device = 0, .per_hour = 0};
        return rules;
    }

    /// A world that lost its bots would look fast.
    void check_that_all_are_here() const {
        if (const auto here = world_.player_count(); here != bots_.size()) {
            throw std::runtime_error{"Only " + std::to_string(here) + " bots are in the world"};
        }
    }
    void pass(std::chrono::seconds time) {
        for (const auto ends_at = Clock::now() + time; Clock::now() < ends_at;) {
            step();
        }
    }

    void step() {
        std::this_thread::sleep_until(clock_.next_step_at());
        static_cast<void>(clock_.take_due_steps(Clock::now()));
        const auto start = Clock::now();
        world_.step(start);
        steps_.push_back(Clock::now() - start);
        for (auto& bot : bots_) {
            bot.step(&Clock::now);
            for (const auto& answer : bot.client().known().land.take_answers()) {
                const auto asked = asked_.extract(Asked{&bot, answer.request()});
                if (answer.refusal()) {
                    ++refusals_;
                } else if (asked) {
                    waits_.push_back(Clock::now() - asked.mapped());
                }
            }
        }
    }

    void look_at_maps(std::uint32_t step) {
        constexpr auto kSteps = std::uint32_t{client::CitySurvey::kTimeToTrust.count()} *
                                kStepsPerSecond;
        std::uint32_t number = 0;
        for (auto& bot : bots_) {
            if (++number <= open_maps_ && (step + number) % kSteps == 0) {
                static_cast<void>(bot.client().ask(client::CityQuestion{SpeedTowns::view(), kMapMetres}));
            }
        }
    }

    /// Most of them own nothing around them.
    void paint_one(std::uint32_t color) {
        for (std::size_t i = 0; i < bots_.size() && !next_paints(color); ++i) {
        }
    }

    bool next_paints(std::uint32_t color) {
        next_ = next_ == bots_.end() || std::next(next_) == bots_.end() ? bots_.begin()
                                                                        : std::next(next_);
        auto& client = next_->client();
        const auto person = client.known_land().person_of(client.player());
        for (const auto& [square, things] : client.known().things.squares()) {
            for (const auto& thing : *things) {
                if (thing.owner == person) {
                    auto form = thing.form;
                    form.color = color;
                    const auto request = client.ask(
                        things::ThingRequest{things::ChangeThing{thing.id, form, thing.pose}});
                    asked_[Asked{&*next_, request}] = Clock::now();
                    return true;
                }
            }
        }
        return false;
    }

    /// How many each of them knows.
    [[nodiscard]] std::size_t things_known() {
        std::size_t count = 0;
        for (auto& bot : bots_) {
            for (const auto& [square, things] : bot.client().known().things.squares()) {
                count += things->size();
            }
        }
        return count / bots_.size();
    }

    void claim(std::uint32_t count) {
        for (std::uint32_t i = 0; i < count; ++i) {
            next_ = next_ == bots_.end() || std::next(next_) == bots_.end() ? bots_.begin()
                                                                            : std::next(next_);
            const auto place = SpeedTowns::unclaimed(claims_++);
            const auto request =
                next_->client().ask(land::LandRequest{land::ClaimCity{place, "Claimed"}});
            asked_[Asked{&*next_, request}] = Clock::now();
        }
    }
    void wait_for_answers() {
        for (const auto gives_up_at = Clock::now() + std::chrono::minutes{2};
             !asked_.empty() && Clock::now() < gives_up_at;) {
            step();
        }
    }

    void report(const char* what) {
        std::printf("%s\n", what);
        print("  step of the world", steps_);
        print("  from request to answer", waits_);
        print("  storing one change", store_->take_times());
        std::printf("  %zu refused, %zu not answered, %zu things known to each\n", refusals_,
                    asked_.size(), things_known());
        std::fflush(stdout);
        steps_.clear();
        waits_.clear();
        refusals_ = 0;
    }
    static void print(const char* what, std::vector<Clock::duration> times) {
        if (times.empty()) {
            return;
        }
        std::ranges::sort(times);
        const auto at = [&](std::size_t percent) {
            return Milliseconds{times[(times.size() - 1) * percent / 100]}.count();
        };
        std::printf("%-26s %6zu times, median %8.3f ms, 99%% within %8.3f ms, longest %8.3f ms\n",
                    what, times.size(), at(50), at(99), at(100));
    }

    net::LoopbackNetwork network_;
    Transport transport_{network_.attach(kServer)};
    std::shared_ptr<Store> store_;
    server::WorldServer<Transport, Store> world_;
    std::list<Bot<Transport>> bots_;
    TickClock clock_{kStepsPerSecond, Clock::now()};

    typename std::list<Bot<Transport>>::iterator next_ = bots_.end();
    std::int32_t claims_ = 0;
    std::uint32_t open_maps_ = 0;
    std::uint32_t paints_per_second_ = 0;
    std::map<Asked, Clock::time_point> asked_;
    std::vector<Clock::duration> steps_;
    std::vector<Clock::duration> waits_;
    std::size_t refusals_ = 0;
};

}  // namespace vw::bot
