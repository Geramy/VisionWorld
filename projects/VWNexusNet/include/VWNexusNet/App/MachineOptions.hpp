#pragma once

#include <VWNexusNet/Identity/PublicKey.hpp>
#include <VWNexusNet/Net/NetworkSettings.hpp>

#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>

namespace vw::nexus {

/// How to start one of the owner's other machines.
struct MachineOptions {
    static constexpr const char* kUsage =
        "vw_machine --place helper|spare --founder key of the first keeper\n"
        "       --data directory for its identity [--name vision-world-<place>]\n"
        "       [--invite file with the invite, needed once] [--show-address yes]\n"
        "       [--try-rights yes]";

    [[nodiscard]] static MachineOptions from(const CommandLine& line) {
        const auto place = line.text("place", "");
        const auto founder = PublicKey::parse(line.text("founder", ""));
        const std::filesystem::path data = line.text("data", "");
        if ((place != "helper" && place != "spare") || !founder || data.empty()) {
            throw std::invalid_argument("--place, --founder and --data are needed");
        }
        return {place == "helper",
                *founder,
                data,
                line.text("name", "vision-world-" + place),
                line.text("invite", (data / "invite").string()),
                line.text("show-address", "no") == "yes",
                line.text("try-rights", "no") == "yes",
                NetworkSettings::from(line)};
    }

    /// Will run a part of the world. If not, it stands by for the keeper of the group.
    bool is_helper;
    PublicKey founder;
    std::filesystem::path data;
    std::string name;
    std::filesystem::path invite;
    bool shows_address;
    /// Makes an empty group and removes it again wherever it is an admin, once.
    bool tries_rights;
    NetworkSettings network;
};

}  // namespace vw::nexus
