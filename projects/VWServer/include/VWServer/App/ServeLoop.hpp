#pragma once

#include <VWServer/World/WorldRules.hpp>
#include <VWServer/World/WorldServer.hpp>
#include <VWShared/Core/StopSignal.hpp>
#include <VWShared/Core/TickClock.hpp>

#include <chrono>
#include <cstdio>
#include <thread>

namespace vw::server {

/// Runs a world in real time.
class ServeLoop {
public:
    /// Until the program is asked to stop. Prints how many players there are.
    template <typename Transport>
    static void run(Transport& transport, const WorldRules& rules) {
        WorldServer world{transport, rules};
        TickClock clock{rules.tick_rate_hz, std::chrono::steady_clock::now()};
        auto players = world.player_count();
        while (!StopSignal::received()) {
            std::this_thread::sleep_until(clock.next_step_at());
            const auto now = std::chrono::steady_clock::now();
            // After a delay one step is enough, as it makes up the time.
            if (clock.take_due_steps(now) > 0) {
                world.step(now);
            }
            transport.flush();

            if (world.player_count() != players) {
                players = world.player_count();
                std::printf("Players: %zu\n", players);
                std::fflush(stdout);
            }
        }
        std::puts("Stopped");
    }
};

}  // namespace vw::server
