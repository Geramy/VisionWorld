#pragma once

#include <VWNexusNet/Keeper/KeeperRights.hpp>
#include <VWNexusNet/Net/NetworkSettings.hpp>

#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <string>

namespace vw::nexus {

/// How to start the keeper of the group.
struct KeeperOptions {
    static constexpr const char* kUsage =
        "vw_keeper --data directory for the identity that owns the group --socket path\n"
        "       --desk-user name --world-user name [--worlds 1] [--name vision-world-keeper]";

    [[nodiscard]] static KeeperOptions from(const CommandLine& line) {
        KeeperOptions options{line.text("data", ""),
                              line.text("socket", ""),
                              KeeperRights::of(line.text("desk-user", ""),
                                               line.text("world-user", "")),
                              line.number<std::uint16_t>("worlds", 1),
                              line.text("name", "vision-world-keeper"),
                              NetworkSettings::from(line)};
        if (options.data.empty() || options.socket.empty()) {
            throw std::invalid_argument("--data and --socket are needed");
        }
        return options;
    }

    std::filesystem::path data;
    std::filesystem::path socket;
    KeeperRights rights;
    std::uint16_t worlds;
    std::string name;
    NetworkSettings network;
};

}  // namespace vw::nexus
