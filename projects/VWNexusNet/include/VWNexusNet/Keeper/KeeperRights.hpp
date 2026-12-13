#pragma once

#include <VWNexusNet/Keeper/KeeperRequest.hpp>

#include <sys/types.h>
#include <unistd.h>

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
        if (wish == Wish::HelperPlace || wish == Wish::SparePlace ||
            wish == Wish::SpareCertificate) {
            return is_owner(user);
        }
        const auto is_for_world = wish == Wish::WorldPlace || wish == Wish::WorldCertificate;
        return user == (is_for_world ? world : desk);
    }

    [[nodiscard]] bool knows(uid_t user) const {
        return user == desk || user == world || is_owner(user);
    }

    uid_t desk;
    uid_t world;

private:
    /// Who can read the key of the group anyway.
    [[nodiscard]] static bool is_owner(uid_t user) { return user == 0 || user == ::geteuid(); }
};

}  // namespace vw::nexus
