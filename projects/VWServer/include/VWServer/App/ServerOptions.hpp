#pragma once

#include <VWShared/Core/CommandLine.hpp>

#include <cstddef>
#include <cstdint>
#include <string>

namespace vw::server {

/// How to start a server. Only this machine can reach it unless asked otherwise.
struct ServerOptions {
    static constexpr const char* kUsage =
        "vw_server [--listen 127.0.0.1] [--port 7777] [--max-players 256]\n"
        "          [--connections-per-device 4]  or 0 for any number, as on 127.0.0.1\n"
        "          [--unencrypted-test yes]  lets others on the network see everything";

    /// Throws std::invalid_argument for an address that others can reach, unless this
    /// is a test.
    [[nodiscard]] static ServerOptions from(const CommandLine& line);

    std::string listen_address;
    std::uint16_t port;
    std::uint16_t max_players;
    std::uint16_t connections_per_device;
};

}  // namespace vw::server
