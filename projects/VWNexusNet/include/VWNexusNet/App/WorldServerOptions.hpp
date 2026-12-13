#pragma once

#include <VWNexusNet/Net/NetworkSettings.hpp>

#include <VWServer/App/PlanetOptions.hpp>
#include <VWServer/Ownership/OwnershipOptions.hpp>
#include <VWServer/World/WorldRules.hpp>

#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <string>

namespace vw::nexus {

/// How to start a world server inside the Nexus network.
struct WorldServerOptions {
    static constexpr const char* kUsage =
        "vw_server_nexus --data directory for its identity --keeper socket of vw_keeper\n"
        "       [--name vision-world] [--max-players 256] [--connections-per-device 4]\n"
        "       [--tunnel-port 51820] [--join-friends no]\n"
        "       [--planet /usr/local/share/vision-world/planet]  with planet.plan and places.txt\n"
        "       [--arrive-east 0]  where people arrive, in metres from the start";

    /// Where install_server.sh puts it.
    static constexpr const char* kPlanet = "/usr/local/share/vision-world/planet";

    [[nodiscard]] static WorldServerOptions from(const CommandLine& line) {
        const auto planet = server::PlanetOptions::from(line, kPlanet);
        WorldServerOptions options{
            line.text("data", ""),
            line.text("name", "vision-world"),
            {.spawn = planet.start,
             .arrival = planet.arrival,
             .max_players = line.number<std::uint16_t>("max-players", 256),
             .connections_per_device = line.number<std::uint16_t>("connections-per-device", 4),
             .joins_friends = line.text("join-friends", "yes") != "no",
             .ownership = server::OwnershipOptions::from(line)},
            line.number<std::uint16_t>("tunnel-port", 51820),
            line.text("keeper", ""),
            NetworkSettings::from(line)};
        options.rules.land = planet.land;
        if (options.data.empty() || options.keeper.empty()) {
            throw std::invalid_argument("--data and --keeper are needed");
        }
        return options;
    }

    std::filesystem::path data;
    std::string name;
    server::WorldRules rules;
    std::uint16_t tunnel_port;
    std::filesystem::path keeper;
    NetworkSettings network;
};

}  // namespace vw::nexus
