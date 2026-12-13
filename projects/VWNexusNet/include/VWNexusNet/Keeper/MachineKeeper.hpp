#pragma once

#include <VWNexusNet/Group/BanList.hpp>
#include <VWNexusNet/Group/MachineGroup.hpp>
#include <VWNexusNet/Keeper/MachineList.hpp>

#include <filesystem>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace vw::nexus {

/// Gives the owner's machines the rights that the owner's two lists say, and takes
/// away what they do not say. A machine may run a part of the world when it joined as
/// Tier 3 and is an admin of "World servers". A spare keeper is an admin of the group of
/// the players. Nexus itself holds both, so nobody has to believe a machine. For any thread.
class MachineKeeper {
public:
    /// Where the two lists are.
    struct Files {
        std::filesystem::path helpers;
        std::filesystem::path spares;
    };

    /// `identity` is an admin of `players`, the group of the players that `founder` made.
    MachineKeeper(const NexusClient& client, const PublicKey& identity, const PublicKey& founder,
                  std::string players, Files files);

    /// An invite for a machine that is on the list. Nothing for any other.
    [[nodiscard]] std::optional<std::string> place_helper(const PublicKey& machine);
    [[nodiscard]] std::optional<std::string> place_spare(const PublicKey& machine);
    [[nodiscard]] bool is_spare(const PublicKey& machine) const {
        return MachineList::read(files_.spares).has(machine);
    }

    /// Looks at both groups once and puts every right in order. `worlds` are the main
    /// world servers, which may talk to the helpers. Whoever is on `bans` is put out,
    /// whatever the lists say. Says what it did, who waits for what, and what could not
    /// be read; rights stay as they are then.
    [[nodiscard]] std::set<std::string> put_in_order(const std::set<PublicKey>& worlds,
                                                     const BanList& bans);

private:
    using Said = std::set<std::string>;
    using Machines = std::vector<MachineGroup::Machine>;
    using Entries = std::vector<MachineGroup::Entry>;

    /// `players` are the rights in the group of the players.
    void look_after_helpers(const std::set<PublicKey>& worlds, const BanList& bans,
                            const Entries& players, Said& said);
    void look_after_spares(const BanList& bans, const Entries& players, Said& said);
    void show_players_to(const std::set<PublicKey>& allowed, const Machines& machines,
                         const Entries& players, Said& said);
    /// Puts out the banned ones and says who is not on `list`. Returns the others.
    [[nodiscard]] static Machines in_place(MachineGroup& group, Machines machines,
                                           const MachineList& list, const BanList& bans,
                                           Said& said);

    NexusClient client_;
    PublicKey identity_;
    PublicKey founder_;
    std::string players_;
    Files files_;
    /// Invites are asked for while the rights are put in order.
    std::mutex mutex_;
    MachineGroup helpers_;
    MachineGroup spares_;
};

}  // namespace vw::nexus
