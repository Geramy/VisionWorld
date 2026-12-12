#pragma once

#include <VWNexusNet/Desk/DeskSettings.hpp>
#include <VWNexusNet/Net/NetworkSettings.hpp>

#include <VWServer/Ownership/OwnershipOptions.hpp>
#include <VWServer/World/WorldRules.hpp>

#include <cstdint>
#include <filesystem>
#include <string>

namespace vw::nexus {

/// How to start a world server inside the Nexus network.
struct WorldServerOptions {
    static constexpr const char* kUsage =
        "vw_server_nexus --data directory for its identity [--name vision-world]\n"
        "       [--max-players 256] [--connections-per-device 4] [--tunnel-port 51820]\n"
        "       [--desk-listen 0.0.0.0] [--desk-port 8443]";

    [[nodiscard]] static WorldServerOptions from(const CommandLine& line) {
        WorldServerOptions options{
            line.text("data", ""),
            line.text("name", "vision-world"),
            {.max_players = line.number<std::uint16_t>("max-players", 256),
             .connections_per_device = line.number<std::uint16_t>("connections-per-device", 4),
             .ownership = server::OwnershipOptions::from(line)},
            line.number<std::uint16_t>("tunnel-port", 51820),
            line.text("desk-listen", "0.0.0.0"),
            line.number<std::uint16_t>("desk-port", DeskSettings::kUsualPort),
            NetworkSettings::from(line)};
        if (options.data.empty()) {
            throw std::invalid_argument("--data is needed");
        }
        return options;
    }

    std::filesystem::path data;
    std::string name;
    server::WorldRules rules;
    std::uint16_t tunnel_port;
    std::string desk_address;
    std::uint16_t desk_port;
    NetworkSettings network;
};

}  // namespace vw::nexus
