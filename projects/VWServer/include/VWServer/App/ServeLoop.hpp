#pragma once

#include <VWServer/World/WorldRules.hpp>
#include <VWServer/World/WorldServer.hpp>
#include <VWShared/Core/StopSignal.hpp>
#include <VWShared/Core/TickClock.hpp>

#include <chrono>
#include <cstdio>
#include <memory>
#include <string>
#include <thread>
#include <utility>

namespace vw::server {

/// Runs a world in real time.
class ServeLoop {
public:
    /// Until the program is asked to stop. `store` keeps who owns the land, and `mail` the
    /// messages that wait. Prints `ready` once people can come, and then how many players
    /// there are.
    template <typename Transport, typename Store, typename MailStore>
    static void run(Transport& transport, const WorldRules& rules, std::shared_ptr<Store> store,
                    std::shared_ptr<MailStore> mail, const std::string& ready) {
        WorldServer world{transport, rules, std::move(store), std::move(mail)};
        // So that nobody who comes has to wait for the land around the spawn.
        world.land().generator().prepare_around(rules.spawn);
        world.land().generator().wait_for(rules.spawn);
        std::puts(ready.c_str());
        std::fflush(stdout);
        TickClock clock{rules.tick_rate_hz, std::chrono::steady_clock::now()};
        auto players = world.player_count();
        unsigned long long steps_made = 0;
        unsigned long long steps_due = 0;
        while (!StopSignal::received()) {
            std::this_thread::sleep_until(clock.next_step_at());
            const auto now = std::chrono::steady_clock::now();
            // After a delay one step is enough, as it makes up the time.
            if (clock.take_due_steps(now) > 0) {
                const auto before = world.tick();
                world.step(now);
                // Those without time are never made up for.
                steps_made += players > 0 ? 1 : 0;
                steps_due += players > 0 ? world.tick() - before : 0;
            }
            transport.flush();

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
        std::puts("Stopped");
    }

private:
    static constexpr std::chrono::seconds kTimeToStore{10};
};

}  // namespace vw::server
