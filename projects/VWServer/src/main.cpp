#include <VWServer/App/ServerOptions.hpp>
#include <VWServer/World/WorldServer.hpp>
#include <VWShared/Core/OpenFileLimit.hpp>
#include <VWShared/Core/StopSignal.hpp>
#include <VWShared/Core/TickClock.hpp>
#include <VWShared/Net/SocketTransport.hpp>

#include <cstdio>
#include <exception>
#include <span>
#include <thread>

namespace {

void serve(const vw::server::ServerOptions& options) {
    auto transport = vw::net::SocketTransport::listen(options.listen_address, options.port,
                                                      options.max_players);
    const vw::server::WorldRules rules;
    vw::server::WorldServer world{transport, rules};
    std::printf("Listening on %s:%u\n", options.listen_address.c_str(), transport.port());
    std::fflush(stdout);

    vw::TickClock clock{rules.tick_rate_hz, std::chrono::steady_clock::now()};
    auto players = world.player_count();
    while (!vw::StopSignal::received()) {
        std::this_thread::sleep_until(clock.next_step_at());
        const auto now = std::chrono::steady_clock::now();
        for (auto due = clock.take_due_steps(now); due > 0; --due) {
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

}  // namespace

int main(int argc, char** argv) {
    try {
        vw::StopSignal::listen();
        vw::OpenFileLimit::raise();
        const std::span<const char* const> arguments{argv + 1, static_cast<std::size_t>(argc - 1)};
        serve(vw::server::ServerOptions::from({arguments, {"listen", "port", "max-players"}}));
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\nUsage: %s\n", error.what(), vw::server::ServerOptions::kUsage);
        return 2;
    }
}
