#include <VWBot/Town/TownErrand.hpp>
#include <VWClientCore/Net/SocketVisitor.hpp>

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <span>

/// Builds the town on a vw_trusting_server, or takes it away: `--port N --do build`.
int main(int argc, char** argv) {
    using Transport = vw::client::SocketVisitor;
    try {
        const std::span<const char* const> arguments{argv + 1, static_cast<std::size_t>(argc - 1)};
        const vw::CommandLine line{arguments, {"host", "port", "do"}};
        const vw::bot::TownErrand<Transport> errand{line};
        Transport transport{vw::net::SocketTransport::connect(line.text("host", "127.0.0.1"),
                                                              line.number<std::uint16_t>("port", 0), std::chrono::seconds{30}),
                            "Town builder"};
        return errand.run(transport);
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\nUsage: vw_town --port 7777 [--host 127.0.0.1] %s\n", error.what(),
                     vw::bot::TownErrand<Transport>::kUsage);
        return 2;
    }
}
