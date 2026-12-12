#include "TrustingTransport.hpp"

#include <VWServer/App/ServeLoop.hpp>
#include <VWServer/App/ServerOptions.hpp>
#include <VWServer/Ownership/LandKeeping.hpp>
#include <VWShared/Core/OpenFileLimit.hpp>
#include <VWShared/Core/StopSignal.hpp>
#include <VWShared/Net/SocketAddress.hpp>
#include <VWShared/Net/SocketTransport.hpp>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>

namespace {

/// Throws where a stranger could come in, or harm land that someone cares about.
void check_is_harmless(const vw::server::ServerOptions& options) {
    const auto addresses = vw::net::SocketAddress::resolve(options.listen_address, options.port);
    if (!std::ranges::all_of(addresses, &vw::net::SocketAddress::is_private)) {
        throw std::invalid_argument("this server believes everyone, so it listens only on an "
                                    "address of this machine or of a home network");
    }
    const auto has_database =
        std::getenv("VW_DATABASE") != nullptr || std::getenv("VW_DATABASE_FILE") != nullptr;
    if (has_database && !std::ranges::all_of(addresses, &vw::net::SocketAddress::is_loopback)) {
        throw std::invalid_argument("this server believes everyone, so it uses a database only "
                                    "when nobody but this machine can reach it");
    }
}

}  // namespace

/// A server for tests that believes everyone who says who they are. It takes the options of
/// vw_server.
int main(int argc, char** argv) {
    try {
        vw::StopSignal::listen();
        vw::OpenFileLimit::raise();
        const std::span<const char* const> arguments{argv + 1, static_cast<std::size_t>(argc - 1)};
        const auto options = vw::server::ServerOptions::from(
            {arguments, vw::server::ServerOptions::kNames});
        check_is_harmless(options);
        const vw::server::WorldRules rules{.max_players = options.max_players,
                                           .connections_per_device = options.connections_per_device,
                                           .ownership = options.ownership};
        auto sockets = vw::net::SocketTransport::listen(options.listen_address, options.port,
                                                        rules.max_connections());
        const auto ready = "Listening on " + options.listen_address + ":" +
                           std::to_string(sockets.port());
        std::puts("FOR TESTS ONLY: believes everyone who says who they are");
        std::fflush(stdout);
        vw::bot::TrustingTransport transport{std::move(sockets)};
        vw::server::LandKeeping::with_store([&](auto store, auto mail) {
            vw::server::ServeLoop::run(transport, rules, std::move(store), std::move(mail),
                                       ready);
        });
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 2;
    }
}
