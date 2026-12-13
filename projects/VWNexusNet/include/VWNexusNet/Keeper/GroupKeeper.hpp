#pragma once

#include <VWNexusNet/Desk/CodePlaces.hpp>
#include <VWNexusNet/Group/GroupOwner.hpp>
#include <VWNexusNet/Identity/OwnerCertificate.hpp>
#include <VWNexusNet/Keeper/KeeperRequest.hpp>
#include <VWNexusNet/Keeper/MachineKeeper.hpp>
#include <VWNexusNet/Keeper/WorldRegister.hpp>
#include <VWNexusNet/Net/NexusClient.hpp>

#include <LemonadeNexusSDK/Identity.hpp>

#include <chrono>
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
        /// Where the WorldRegister is.
        std::filesystem::path register_file;
        /// Says which group it is, from the first start on.
        std::filesystem::path group;
        /// So many world servers may be in the group.
        std::size_t worlds = 1;
        MachineKeeper::Files machines{};
        /// Who made the group, when this is the spare that took over from them, and the
        /// KeeperLicence that it has from them.
        std::optional<PublicKey> founder{};
        std::filesystem::path licence{};
    };

    /// Who left the group in one round.
    struct Round {
        std::set<PublicKey> banned;
        /// Were in the place of a world server without being one.
        std::set<PublicKey> strangers;
        /// Is in such a place and may be a world server that has not said so since the
        /// register was lost. They stay, but no app takes them for a server.
        std::set<PublicKey> unknown;
        /// Had to go, but the network did not do it. The next round tries again.
        std::set<PublicKey> failed;
        std::size_t players = 0;
    };

    /// Throws std::runtime_error when `owner` has no group or the register is broken.
    GroupKeeper(const NexusClient& client, const lnsdk::Identity& owner, Options options);

    /// For a KeeperServer. Empty for no.
    [[nodiscard]] std::string answer(const KeeperRequest& request);

    /// Puts out everyone on the list of bans, which may change at any time, and so
    /// also a world server that is no more, and whoever took the place of one. Throws
    /// std::runtime_error when the list cannot be read or the network does
    /// not say who is there.
    Round put_out();

    /// The rights of the owner's other machines, see MachineKeeper.
    [[nodiscard]] std::set<std::string> put_machines_in_order() {
        return machines_.put_in_order(worlds_.devices(), BanList::read(options_.bans));
    }

private:
    [[nodiscard]] std::optional<std::string> place_world(const PublicKey& device);
    [[nodiscard]] std::string certify_world(const PublicKey& device);
    [[nodiscard]] std::string certify_spare(const PublicKey& machine) const;
    /// Throws std::runtime_error when this is a spare and may not sign.
    [[nodiscard]] std::string sign(const PublicKey& key, OwnerCertificate::Purpose purpose) const;
    [[nodiscard]] bool is_banned(const PublicKey& device) const;

    Options options_;
    lnsdk::Identity identity_;
    GroupOwner owner_;
    CodePlaces player_codes_;
    CodePlaces world_places_;
    WorldRegister worlds_;
    MachineKeeper machines_;
    /// So that a world server in the wrong hands cannot keep the network busy.
    std::chrono::steady_clock::time_point next_look_;
};

}  // namespace vw::nexus
