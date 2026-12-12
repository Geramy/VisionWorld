#include <VWServer/App/ServeLoop.hpp>
#include <VWServer/App/ServerOptions.hpp>
#include <VWShared/Core/OpenFileLimit.hpp>
#include <VWShared/Core/StopSignal.hpp>
#include <VWShared/Net/SocketTransport.hpp>

#include <cstdio>
#include <exception>
#include <span>

int main(int argc, char** argv) {
    try {
        vw::StopSignal::listen();
        vw::OpenFileLimit::raise();
        const std::span<const char* const> arguments{argv + 1, static_cast<std::size_t>(argc - 1)};
        const auto options = vw::server::ServerOptions::from(
            {arguments,
             {"listen", "port", "max-players", "connections-per-device", "unencrypted-test"}});
        const vw::server::WorldRules rules{
            .max_players = options.max_players,
            .connections_per_device = options.connections_per_device};
        auto transport = vw::net::SocketTransport::listen(options.listen_address, options.port,
                                                          rules.max_connections());
        std::printf("Listening on %s:%u\n", options.listen_address.c_str(), transport.port());
        std::fflush(stdout);
        vw::server::ServeLoop::run(transport, rules);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\nUsage: %s\n", error.what(), vw::server::ServerOptions::kUsage);
        return 2;
    }
}
