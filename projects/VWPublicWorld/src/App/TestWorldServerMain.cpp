#include <VWPublicWorld/Net/TestWorldTransport.hpp>

#include <VWServer/App/ServeLoop.hpp>
#include <VWServer/App/ServerOptions.hpp>
#include <VWServer/Ownership/LandKeeping.hpp>
#include <VWShared/Core/OpenFileLimit.hpp>
#include <VWShared/Core/StopSignal.hpp>
#include <VWShared/Net/SocketAddress.hpp>
#include <VWShared/Net/SocketTransport.hpp>

#include <cstdio>
#include <cstdlib>
#include <exception>
#include <span>
#include <stdexcept>
#include <string>

/// The server of the public test world. It takes the options of vw_server. Anyone can join
/// and read along, and everything is forgotten when it stops.
int main(int argc, char** argv) {
    try {
        vw::StopSignal::listen();
        vw::OpenFileLimit::raise();
        if (std::getenv("VW_DATABASE") != nullptr || std::getenv("VW_DATABASE_FILE") != nullptr) {
            throw std::invalid_argument("the public test world never uses a database");
        }
        const std::span<const char* const> arguments{argv + 1, static_cast<std::size_t>(argc - 1)};
        const auto options = vw::server::ServerOptions::from(
            {arguments, vw::server::ServerOptions::kNames});
        const vw::server::WorldRules rules{.max_players = options.max_players,
                                           .connections_per_device = options.connections_per_device,
                                           .ownership = options.ownership};
        auto sockets = vw::net::SocketTransport::listen(options.listen_address, options.port,
                                                        rules.max_connections());
        const auto ready = "Listening on " + options.listen_address + ":" +
                           std::to_string(sockets.port());
        std::puts("PUBLIC TEST WORLD: nothing is encrypted, anyone can join, nothing is kept");
        std::fflush(stdout);
        const auto own =
            vw::net::SocketAddress::resolve(options.listen_address, options.port).front();
        vw::publicworld::TestWorldTransport transport{std::move(sockets), own.host()};
        vw::server::LandKeeping::with_store([&](auto store, auto mail) {
            vw::server::ServeLoop::run(transport, rules, std::move(store), std::move(mail), ready);
        });
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 2;
    }
}
