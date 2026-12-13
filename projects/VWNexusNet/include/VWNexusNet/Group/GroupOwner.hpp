#pragma once

#include <VWNexusNet/Group/BanList.hpp>
#include <VWNexusNet/Identity/PublicKey.hpp>
#include <VWNexusNet/Net/NexusClient.hpp>

#include <cstddef>
#include <filesystem>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace vw::nexus {

/// Runs the group of the world: hands out codes and shows people the door. Its
/// identity made the group. The servers that run the world need not be the same.
class GroupOwner {
public:
    /// The file `memory` holds which group it is. `founder` made it, if that was not
    /// `identity` itself but another admin. Throws std::runtime_error when there is none,
    /// or not that one any more.
    GroupOwner(NexusClient client, const PublicKey& identity,
               const std::filesystem::path& memory,
               const std::optional<PublicKey>& founder = std::nullopt);

    /// A Nexus invite for one player, or nothing when the network refuses. Players
    /// reach the devices placed in the group, and not each other.
    [[nodiscard]] std::optional<std::string> invite_player();

    /// An invite that places a device in the group, if it is the first thing that the
    /// device joins the network with.
    [[nodiscard]] std::optional<std::string> invite_world();

    /// A device that is placed in the group itself: not a member from elsewhere, and not
    /// a machine in one of the MachineGroups inside it.
    struct Placed {
        PublicKey key;
        std::string node;
        /// No world server has this right.
        bool may_connect;
    };
    /// Who is in the group, without this identity.
    struct Census {
        std::vector<Placed> placed;
        std::size_t players = 0;
    };
    /// Nothing when the network does not say.
    [[nodiscard]] std::optional<Census> count();

    [[nodiscard]] const std::string& group() const { return group_; }

    bool remove(const Placed& device);
    struct Removal {
        std::set<PublicKey> done;
        std::set<PublicKey> failed;
    };
    /// Puts out everyone on `list`.
    Removal remove(const BanList& list);

private:
    [[nodiscard]] std::optional<std::string> invite(const std::vector<std::string>& permissions);

    NexusClient client_;
    PublicKey identity_;
    std::string group_;
};

}  // namespace vw::nexus
