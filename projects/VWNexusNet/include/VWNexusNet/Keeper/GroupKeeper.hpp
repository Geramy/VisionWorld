#pragma once

#include <VWNexusNet/Desk/CodePlaces.hpp>
#include <VWNexusNet/Group/GroupOwner.hpp>
#include <VWNexusNet/Keeper/KeeperRequest.hpp>
#include <VWNexusNet/Net/NexusClient.hpp>

#include <LemonadeNexusSDK/Identity.hpp>

#include <cstddef>
#include <filesystem>
#include <optional>
#include <set>
#include <string>

namespace vw::nexus {

/// Does all that takes the key of the group, and as little as that. It has limits of
/// its own, for the day that the desk or the world server is in the wrong hands.
class GroupKeeper {
public:
    struct Options {
        std::filesystem::path bans;
        /// So many world servers may be in the group.
        std::size_t worlds = 1;
    };

    /// Throws std::runtime_error when `owner` has no group.
    GroupKeeper(const NexusClient& client, const lnsdk::Identity& owner, Options options);

    /// For a KeeperServer. Empty for no.
    [[nodiscard]] std::string answer(const KeeperRequest& request);

    /// Puts out everyone on the list of bans, which may change at any time, and so
    /// also a world server that is no more. Returns who they were. Throws
    /// std::runtime_error when the list cannot be read.
    std::set<PublicKey> apply_bans();

private:
    [[nodiscard]] std::optional<std::string> place_world();

    Options options_;
    lnsdk::Identity identity_;
    GroupOwner owner_;
    CodePlaces player_codes_;
    CodePlaces world_places_;
};

}  // namespace vw::nexus
