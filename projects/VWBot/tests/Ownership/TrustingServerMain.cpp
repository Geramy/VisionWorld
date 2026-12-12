#include "TrustingTransport.hpp"

#include <VWServer/App/ServeLoop.hpp>
#include <VWServer/Ownership/LandKeeping.hpp>
#include <VWShared/Core/StopSignal.hpp>
#include <VWShared/Net/SocketTransport.hpp>

#include <cstdio>
#include <exception>
#include <utility>

/// A server for tests that believes everyone who says who they are. Only this machine can
/// reach it.
int main() {
    try {
        vw::StopSignal::listen();
        const vw::server::WorldRules rules{.connections_per_device = 0};
        auto sockets = vw::net::SocketTransport::listen("127.0.0.1", 0, rules.max_connections());
        std::printf("Listening on 127.0.0.1:%u\n", sockets.port());
        std::fflush(stdout);
        vw::bot::TrustingTransport transport{std::move(sockets)};
        vw::server::LandKeeping::with_store([&](auto store) {
            vw::server::ServeLoop::run(transport, rules, std::move(store));
        });
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 2;
    }
}
