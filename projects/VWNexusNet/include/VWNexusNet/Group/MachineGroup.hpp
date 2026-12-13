#pragma once

#include <VWNexusNet/Identity/PublicKey.hpp>
#include <VWNexusNet/Net/NexusClient.hpp>

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace vw::nexus {

/// A group inside that of the players, for machines of the owner. Players may not read
/// it, so they never take these for world servers. An admin of the group of the players
/// is one here too, and an admin of this one has no say over the players.
class MachineGroup {
public:
    using Permissions = std::vector<std::string>;

    static constexpr const char* kWorldServers = "World servers";
    static constexpr const char* kKeepers = "Keepers";

    /// All that an admin has. Nexus wants each of them named.
    static const Permissions kAdmin;
    /// Reaches the machines and is reached by them, and sees what rights they have.
    static const Permissions kColleague;
    /// Sees who is in a group, and no more.
    static const Permissions kLook;

    struct Machine {
        PublicKey key;
        std::string node;
        std::string name;
        /// Joined as a server, not as somebody's device.
        bool is_tier3;
        /// Of this group.
        bool is_admin;
    };
    struct Entry {
        PublicKey key;
        Permissions permissions;
    };

    /// `parent` is the group of the players and `name` is what this one is called. Which
    /// one it is stays in the file `memory`, as its admins may give it another name.
    /// Without a file it is found by its name alone.
    MachineGroup(NexusClient client, std::string parent, std::string name,
                 std::filesystem::path memory = {});

    /// An invite that places a machine here and gives it no other right. Makes the group
    /// the first time, in the name of `founder` who made that of the players: if somebody
    /// deletes it, Nexus takes the rights of the key on it away from the group around it,
    /// but not from one that has the same key. Nothing when the network refuses.
    [[nodiscard]] std::optional<std::string> invite(const PublicKey& founder);

    /// False while nobody has been invited. These throw std::runtime_error when the
    /// network does not answer, or the group was there and is gone.
    [[nodiscard]] bool exists();
    [[nodiscard]] std::vector<Machine> machines();
    [[nodiscard]] std::vector<Entry> entries();

    /// Puts it out for good: Nexus never lets its key in again.
    [[nodiscard]] bool remove(const Machine& machine);

    /// Sets exactly these permissions, and none takes the key out of the list.
    [[nodiscard]] bool assign(const PublicKey& key, const Permissions& permissions);

    /// The same two for any group that this identity is an admin of.
    [[nodiscard]] static std::vector<Entry> entries_of(lnsdk::LemonadeNexusClient& client,
                                                       const std::string& group);
    [[nodiscard]] static bool assign_in(lnsdk::LemonadeNexusClient& client,
                                        const std::string& group, const PublicKey& key,
                                        const Permissions& permissions);

private:
    [[nodiscard]] std::string find() const;
    void remember(const std::string& group);
    [[nodiscard]] bool make(const PublicKey& founder);

    NexusClient client_;
    std::string parent_;
    std::string name_;
    std::filesystem::path memory_;
    /// Empty until it is found.
    std::string group_;
};

}  // namespace vw::nexus
