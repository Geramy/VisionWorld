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
        "          [--connections-per-device 4]  or 0 for any number, as on 127.0.0.1";

    [[nodiscard]] static ServerOptions from(const CommandLine& line) {
        const auto address = line.text("listen", "127.0.0.1");
        // All programs on this machine have the same address.
        const std::uint16_t per_device = address == "127.0.0.1" || address == "::1" ? 0 : 4;
        return {address, line.number<std::uint16_t>("port", 7777),
                line.number<std::uint16_t>("max-players", 256),
                line.number<std::uint16_t>("connections-per-device", per_device)};
    }

    std::string listen_address;
    std::uint16_t port;
    std::uint16_t max_players;
    std::uint16_t connections_per_device;
};

}  // namespace vw::server
