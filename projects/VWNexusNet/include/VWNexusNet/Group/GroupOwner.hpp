#pragma once

#include <VWNexusNet/Group/BanList.hpp>
#include <VWNexusNet/Identity/PublicKey.hpp>
#include <VWNexusNet/Net/NexusClient.hpp>

#include <optional>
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
    [[nodiscard]] std::optional<std::string> issue_invite();

    /// Ends the membership of everyone on `list`. Returns who they were.
    std::vector<PublicKey> remove(const BanList& list);

private:
    NexusClient client_;
    std::string group_;
};

}  // namespace vw::nexus
