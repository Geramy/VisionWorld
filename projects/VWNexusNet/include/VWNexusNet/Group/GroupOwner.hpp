#pragma once

#include <VWNexusNet/Group/BanList.hpp>
#include <VWNexusNet/Identity/PublicKey.hpp>
#include <VWNexusNet/Net/NexusClient.hpp>

#include <LemonadeNexusSDK/Types.hpp>

#include <cstddef>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace vw::nexus {

/// Runs the group of the world: hands out codes and shows people the door. Its
/// identity made the group. The servers that run the world need not be the same.
class GroupOwner {
public:
    /// Throws std::runtime_error when `identity` has no group of its own.
    GroupOwner(NexusClient client, const PublicKey& identity);

    /// A Nexus invite for one player, or nothing when the network refuses. Players
    /// reach the devices placed in the group, and not each other.
    [[nodiscard]] std::optional<std::string> invite_player();

    /// An invite that places a device in the group, if it is the first thing that the
    /// device joins the network with. Players take it for a world server from then on.
    [[nodiscard]] std::optional<std::string> invite_world();

    /// The world servers in the group. Nothing when the network does not say.
    [[nodiscard]] std::optional<std::size_t> count_worlds();

    /// Puts out the players and world servers on `list`. Returns who they were.
    std::set<PublicKey> remove(const BanList& list);

private:
    [[nodiscard]] std::optional<std::string> invite(const std::vector<std::string>& permissions);
    /// All devices placed in the group, except the one of this identity.
    [[nodiscard]] lnsdk::Result<std::vector<lnsdk::NetworkDevice>> worlds();

    NexusClient client_;
    PublicKey identity_;
    std::string group_;
};

}  // namespace vw::nexus
