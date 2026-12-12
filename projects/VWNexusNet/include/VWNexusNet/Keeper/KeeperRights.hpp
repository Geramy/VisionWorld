#pragma once

#include <VWNexusNet/Keeper/KeeperRequest.hpp>

#include <sys/types.h>

#include <string>

namespace vw::nexus {

/// Which user of this machine may ask the keeper for what. A place for a world
/// server is worth more than a code: players trust whoever has one.
struct KeeperRights {
    /// Throws std::invalid_argument when the machine does not know a name.
    [[nodiscard]] static KeeperRights of(const std::string& desk_user,
                                         const std::string& world_user);

    [[nodiscard]] bool allow(uid_t user, KeeperRequest::Wish wish) const {
        using Wish = KeeperRequest::Wish;
        const auto is_for_world = wish == Wish::WorldPlace || wish == Wish::WorldCertificate;
        return user == (is_for_world ? world : desk);
    }

    uid_t desk;
    uid_t world;
};

}  // namespace vw::nexus
