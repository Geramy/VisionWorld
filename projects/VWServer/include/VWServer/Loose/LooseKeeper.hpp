#pragma once

#include <VWLand/Office/LandBooks.hpp>
#include <VWLand/Storage/LandChanges.hpp>
#include <VWLoose/Things/LooseCatalogue.hpp>
#include <VWLoose/Things/ThingBodyId.hpp>
#include <VWServer/Land/LandStore.hpp>
#include <VWServer/Loose/LooseDesk.hpp>
#include <VWServer/Loose/ServerLand.hpp>
#include <VWServer/World/SessionTable.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Packets/Objects/VWLooseGripPacket.hpp>
#include <VWShared/Packets/Objects/VWLooseHandsPacket.hpp>
#include <VWShared/Things/CityFrame.hpp>

#include <concepts>
#include <cstdint>
#include <optional>
#include <type_traits>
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

    /// Loads any already-stored physical things into the loose world at startup.
    void load_things(const land::LandBooks& books) {
        for (const auto& placed : books.things.things().everything().put) {
            if (books.shows(placed) && placed.thing.hold == things::Hold::Loose) {
                put_placed(placed);
            }
        }
    }

    /// Mirrors settled land changes into the loose world: dynamic when Loose, removed otherwise.
    void sync_things(const std::vector<std::optional<land::LandChanges>>& stored,
                     const land::LandBooks& books) {
        for (const auto& entry : stored) {
            if (!entry) {
                continue;
            }
            for (const auto id : entry->things.gone) {
                remove_placed(id);
            }
            for (const auto& placed : entry->things.put) {
                remove_placed(placed.thing.id);
                if (books.shows(placed) && placed.thing.hold == things::Hold::Loose) {
                    put_placed(placed);
                }
            }
        }
    }

    [[nodiscard]] LooseDesk<ServerLand>& desk() { return desk_; }
    void set_meshes(std::shared_ptr<loose::ModelMeshBank> bank) {
        desk_.world().set_meshes(std::move(bank));
    }

private:
    void put_placed(const land::PlacedThing& placed) {
        const auto body = loose::body_id_of(placed.thing.id);
        if (!body) {
            return;
        }
        const auto raw = static_cast<std::uint64_t>(placed.thing.id);
        const things::CityFrame frame{placed.place};
        const auto [x, y, z, w] = placed.thing.pose.turn.rotation();
        const auto axes_turn = physics::Turn::upright(
            physics::Real3::from(frame.axes().up()), physics::Real3::from(frame.axes().right()));
        const auto turn = (axes_turn * physics::Turn{x, y, z, w}).normalized();
        const auto place = place_of(frame.world(placed.thing.pose.place));
        const physics::BodyCard card{.body = *body,
                                     .kind = loose::LooseCatalogue::number(loose::LooseKind::Placed),
                                     .tag = raw};
        if (desk_.world().put_placed(card, placed.thing.form, place, turn,
                                     placed.thing.collision) == physics::Refusal::None) {
            desk_.world().set_interactable(card.body, placed.thing.interactable);
        }
    }

    void remove_placed(ThingId id) {
        if (const auto body = loose::body_id_of(id)) {
            desk_.world().remove(*body);
        }
    }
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
