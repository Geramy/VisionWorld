#pragma once

#include <VWShared/Core/CommandLine.hpp>

#include <cstddef>
#include <cstdint>
#include <string>

namespace vw::server {

/// How to start a server. Only this machine can reach it unless asked otherwise.
struct ServerOptions {
    static constexpr const char* kUsage =
        "vw_server [--listen 127.0.0.1] [--port 7777] [--max-players 256]";

    [[nodiscard]] static ServerOptions from(const CommandLine& line) {
        return {line.text("listen", "127.0.0.1"), line.number<std::uint16_t>("port", 7777),
                line.number<std::uint16_t>("max-players", 256)};
    }

    std::string listen_address;
    std::uint16_t port;
    std::uint16_t max_players;
};

}  // namespace vw::server
