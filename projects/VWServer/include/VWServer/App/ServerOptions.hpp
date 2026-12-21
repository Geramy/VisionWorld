#pragma once

#include <VWServer/App/PlanetOptions.hpp>
#include <VWServer/Ownership/OwnershipOptions.hpp>
#include <VWServer/World/WorldRules.hpp>
#include <VWShared/Core/CommandLine.hpp>

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <string_view>

namespace vw::server {

/// How to start a server. Only this machine can reach it unless asked otherwise.
struct ServerOptions {
    static constexpr const char* kUsage =
        "vw_server [--listen 127.0.0.1] [--port 7777] [--max-players 0]  0 for no limit\n"
        "          [--connections-per-device 4]  or 0 for any number, as on 127.0.0.1\n"
        "          [--unencrypted-test yes]  lets others on the network see everything\n"
        "          [--planet DIRECTORY]  with planet.plan and places.txt, else a smooth ball";

    static constexpr std::initializer_list<std::string_view> kNames{
        "listen", "port", "max-players", "connections-per-device", "unencrypted-test",
        PlanetOptions::kPlanet, PlanetOptions::kArriveEast,
        OwnershipOptions::kPerPerson, OwnershipOptions::kPerDevice, OwnershipOptions::kPerHour,
        OwnershipOptions::kServer};

    /// Throws std::invalid_argument for an address that others can reach, unless this
    /// is a test.
    [[nodiscard]] static ServerOptions from(const CommandLine& line);

    std::string listen_address;
    std::uint16_t port;
    std::uint32_t max_players;
    std::uint16_t connections_per_device;
    OwnershipRules ownership{};
    PlanetOptions planet{};

    /// Of the world that it runs.
    [[nodiscard]] WorldRules rules() const;
};

}  // namespace vw::server
