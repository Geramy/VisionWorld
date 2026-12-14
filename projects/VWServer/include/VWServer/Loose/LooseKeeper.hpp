#pragma once

#include <VWServer/Land/LandStore.hpp>
#include <VWServer/Loose/LooseDesk.hpp>
#include <VWServer/Loose/ServerLand.hpp>
#include <VWServer/World/SessionTable.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Packets/Objects/VWLooseGripPacket.hpp>
#include <VWShared/Packets/Objects/VWLooseHandsPacket.hpp>
#include <concepts>
#include <type_traits>
#include <VWShared/Core/WorldPosition.hpp>

#include <cstdint>
#include <unordered_set>
#include <vector>

namespace vw::server {

/// The packets that the loose desk hears from a player.
template <typename T>
concept LoosePacket = std::same_as<std::remove_cvref_t<T>, packets::VWLooseGripPacket> ||
                      std::same_as<std::remove_cvref_t<T>, packets::VWLooseHandsPacket>;

/// The loose things of the world and the people among them. It owns the loose world and the
/// land it stands on, keeps track of who stands where, and steps it each tick.
template <typename Transport>
class LooseKeeper {
public:
    explicit LooseKeeper(LandStore& land) : desk_(ServerLand{&land}) {}

    void hear(const PlayerSession& who, const packets::VWLooseGripPacket& packet) {
        desk_.handle(who.player(), packet);
    }
    void hear(const PlayerSession& who, const packets::VWLooseHandsPacket& packet) {
        desk_.handle(who.player(), packet);
    }

    /// Steps the loose world for everyone who is in, tells those who left that their things
    /// fall, and tells those near what happened.
    void step(Transport& transport, const SessionTable& sessions, std::uint32_t tick) {
        let_go_of_whoever_left(sessions);
        desk_.step(transport, guests(sessions), tick);
    }

    [[nodiscard]] LooseDesk<ServerLand>& desk() { return desk_; }

private:
    /// The loose world forgets whoever is no longer in the world, so their things fall.
    void let_go_of_whoever_left(const SessionTable& sessions) {
        std::unordered_set<PlayerId> here;
        for (const auto& [peer, session] : sessions) {
            static_cast<void>(peer);
            here.insert(session.player());
        }
        std::erase_if(known_, [&](const PlayerId who) {
            if (here.contains(who)) {
                return false;
            }
            desk_.leave(who);
            return true;
        });
        for (const auto& [peer, session] : sessions) {
            static_cast<void>(peer);
            known_.insert(session.player());
        }
    }

    /// Where everybody stands now, for the loose world to hear and step.
    [[nodiscard]] std::vector<LooseDesk<ServerLand>::Guest> guests(const SessionTable& sessions) {
        std::vector<LooseDesk<ServerLand>::Guest> found;
        for (const auto& [peer, session] : sessions) {
            static_cast<void>(peer);
            found.push_back({peer, session.player(), place_of(session.avatar().position())});
        }
        return found;
    }

    LooseDesk<ServerLand> desk_;
    std::unordered_set<PlayerId> known_;
};

}  // namespace vw::server
