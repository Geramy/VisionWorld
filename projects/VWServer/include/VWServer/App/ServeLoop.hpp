#pragma once

#include <VWServer/App/StepTimes.hpp>
#include <VWServer/World/WorldRules.hpp>
#include <VWServer/World/WorldServer.hpp>
#include <VWShared/Core/StopSignal.hpp>
#include <VWShared/Core/TickClock.hpp>

#include <chrono>
#include <cstdio>
#include <string>
#include <thread>
#include <utility>

namespace vw::server {

/// Runs a world in real time.
class ServeLoop {
public:
    /// Until the program is asked to stop. See WorldStores for `stores`. Prints `ready` once
    /// people can come, and then how many players there are.
    template <typename Transport, typename Stores>
    static void run(Transport& transport, const WorldRules& given, Stores stores,
                    const std::string& ready) {
        auto rules = given;
        rules.files = FileRules::from_environment();
        WorldServer world{transport, rules, std::move(stores.land), std::move(stores.mail),
                          std::move(stores.inventories), std::move(stores.files)};
        // So that nobody who comes has to wait for the land where people arrive.
        world.land().maker().prepare_around(rules.way_in());
        world.land().maker().wait_for(rules.way_in());
        std::puts(ready.c_str());
        std::fflush(stdout);
        TickClock clock{rules.tick_rate_hz, std::chrono::steady_clock::now()};
        auto players = world.player_count();
        unsigned long long steps_made = 0;
        unsigned long long steps_due = 0;
        StepTimes times;
        while (!StopSignal::received()) {
            std::this_thread::sleep_until(clock.next_step_at());
            const auto now = std::chrono::steady_clock::now();
            // After a delay one step is enough, as it makes up the time.
            const auto is_due = clock.take_due_steps(now) > 0;
            if (is_due) {
                const auto before = world.tick();
                world.step(now);
                // Those without time are never made up for.
                steps_made += players > 0 ? 1 : 0;
                steps_due += players > 0 ? world.tick() - before : 0;
            }
            transport.flush();
            if (is_due && players > 0) {
                times.add(std::chrono::steady_clock::now() - now);
            }

            if (world.player_count() != players) {
                players = world.player_count();
                std::printf("Players: %zu\n", players);
                std::fflush(stdout);
            }
        }
        if (!world.finish(kTimeToStore)) {
            std::puts("The database did not answer, so the last changes and messages are lost");
        }
        std::printf("Made %llu of %llu steps while there were players\n", steps_made, steps_due);
        std::printf("A step took %s\n", times.text().c_str());
        std::puts("Stopped");
    }

private:
    static constexpr std::chrono::seconds kTimeToStore{10};
};

}  // namespace vw::server
