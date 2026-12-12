#include <VWServer/App/ServeLoop.hpp>
#include <VWServer/App/ServerOptions.hpp>
#include <VWServer/Ownership/LandKeeping.hpp>
#include <VWShared/Core/OpenFileLimit.hpp>
#include <VWShared/Core/StopSignal.hpp>
#include <VWShared/Net/SocketTransport.hpp>

#include <cstdio>
#include <exception>
#include <span>
#include <string>
#include <utility>

int main(int argc, char** argv) {
    try {
        vw::StopSignal::listen();
        vw::OpenFileLimit::raise();
        const std::span<const char* const> arguments{argv + 1, static_cast<std::size_t>(argc - 1)};
        const auto options = vw::server::ServerOptions::from(
            {arguments, vw::server::ServerOptions::kNames});
        const vw::server::WorldRules rules{
            .max_players = options.max_players,
            .connections_per_device = options.connections_per_device,
            .ownership = options.ownership};
        auto transport = vw::net::SocketTransport::listen(options.listen_address, options.port,
                                                          rules.max_connections());
        const auto ready = "Listening on " + options.listen_address + ":" +
                           std::to_string(transport.port());
        vw::server::LandKeeping::with_store([&](auto store, auto mail) {
            vw::server::ServeLoop::run(transport, rules, std::move(store), std::move(mail), ready);
        });
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\nUsage: %s\n%s\n", error.what(),
                     vw::server::ServerOptions::kUsage, vw::server::OwnershipOptions::kUsage);
        return 2;
    }
}
