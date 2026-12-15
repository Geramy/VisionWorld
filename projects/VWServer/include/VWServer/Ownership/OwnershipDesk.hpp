#pragma once

#include <VWLand/Storage/MemoryLandStore.hpp>
#include <VWServer/Land/LandStore.hpp>
#include <VWServer/Ownership/BorderGuard.hpp>
#include <VWServer/Ownership/LandNews.hpp>
#include <VWServer/Ownership/LandRecords.hpp>
#include <VWServer/Ownership/LandVisitor.hpp>
#include <VWServer/Ownership/OwnershipRules.hpp>
#include <VWServer/Ownership/RequestDesk.hpp>
#include <VWServer/Things/ThingDesk.hpp>
#include <VWServer/Things/ThingFooting.hpp>
#include <VWServer/Things/ThingNews.hpp>
#include <VWServer/Things/ThingWalls.hpp>
#include <VWServer/World/HeightRules.hpp>
#include <VWServer/World/SessionTable.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Net/ITransport.hpp>
#include <VWShared/Packets/Land/VWEntryRefusedPacket.hpp>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace vw::server {

/// All that a world has to do with owning land: who its visitors are, what they ask
/// for, where they may go, and what they are told. Storing happens on another thread.
template <typename Store = land::MemoryLandStore>
class OwnershipDesk {
public:
    /// What the world has to do with its players now.
    struct Orders {
        struct Move {
            PeerId peer;
            /// Empty when there is no open land near.
            std::optional<wire::WorldPosition> to;
        };

        std::vector<PeerId> end_visits;
        std::vector<Move> put_out;
        /// What was stored. Empty when nobody knows what changed.
        std::vector<std::optional<land::LandChanges>> stored;
    };

    /// Throws std::runtime_error when the store does not tell what there is. Nobody can
    /// have a city with the spawn in it.
    OwnershipDesk(std::shared_ptr<Store> store, const OwnershipRules& rules,
                  const wire::WorldPosition& spawn)
        : rules_(rules),
          records_(std::move(store), rules),
          requests_(records_, rules, land::CityPlace::facing_north(spawn)),
          things_(records_, rules.building),
          news_(records_.books()),
          thing_news_(rules.building, kTurnsPerSecond) {}

    /// Someone enters, after proving who they are or not. Returns the person, nobody for
    /// a guest, or `Suspended` for someone who has to go.
    [[nodiscard]] land::Outcome<PersonId> arrive(PeerId peer, const std::optional<PersonKey>& key,
                                                 const std::optional<DeviceKey>& device,
                                                 const std::string& name) {
        const auto person = records_.admit(key, device, name, records_.real_time());
        if (person) {
            visitors_[peer] = {.person = *person, .device = device};
        }
        return person;
    }

    void left(PeerId peer) { visitors_.erase(peer); }

    /// Takes a packet with a request or a question. Returns the packet that answers it, or
    /// nothing when that comes later, from `step`.
    template <typename Packet>
    [[nodiscard]] auto ask(PeerId peer, const Packet& packet, TimePoint now) {
        return requests_.ask(peer, visitors_.at(peer), packet, now);
    }

    /// Takes what a player wants to do with a thing, like `ask`.
    [[nodiscard]] auto build(const PlayerSession& player,
                             const packets::VWThingRequestPacket& packet, const LandStore& ground,
                             TimePoint now) {
        return things_.ask(player.peer(), visitors_.at(player.peer()), packet,
                           player.avatar().position(), ground, now);
    }

    /// Who is suspended, and where imports are written down. `step` says when they are stored.
    [[nodiscard]] LandRecords<Store>& records() { return records_; }

    /// False when the land does not let the player in. They may always go on from where
    /// they should not be, so that they can walk out.
    [[nodiscard]] bool may_go(PeerId peer, const wire::WorldPosition& from,
                              const wire::WorldPosition& to, LandStore& ground) {
        const auto& visitor = visitors_.at(peer);
        const auto closed = closed_at(to, visitor, ground);
        if (!closed || closed_at(from, visitor, ground)) {
            return true;
        }
        refused_.emplace_back(peer, *closed);
        return false;
    }
    /// For someone who comes from far away.
    [[nodiscard]] bool may_enter(PeerId peer, const wire::WorldPosition& place, LandStore& ground) {
        return !closed_at(place, visitors_.at(peer), ground);
    }

    /// One step of the world. Every player in `sessions` must have arrived here.
    template <typename Transport>
    [[nodiscard]] Orders step(net::ITransport<Transport>& transport, const SessionTable& sessions,
                              LandStore& ground, TimePoint now) {
        Orders orders;
        settle(transport, orders);
        ++step_;
        for (const auto& [peer, area] : std::exchange(refused_, {})) {
            if (const auto found = visitors_.find(peer); found != visitors_.end()) {
                say_refused(transport, peer, found->second, area, now);
            }
        }
        for (const auto& [peer, session] : sessions) {
            if ((session.slot() + step_) % kStepsBetweenTurns == 0) {
                attend(transport, session, ground, now, orders);
            }
        }
        return orders;
    }

    [[nodiscard]] const land::LandBooks& books() const { return records_.books(); }
    void set_meshes(std::shared_ptr<loose::ModelMeshBank> bank) { meshes_ = std::move(bank); walls_.set_meshes(meshes_); }
    void set_part_masks(ThingWalls::PartMaskFn fn) { walls_.set_part_masks(std::move(fn)); }
    /// False for who flies, sinks, or went right through something that people built.
    [[nodiscard]] bool may_be(PlayerSession& who, const wire::Move& move, const LandStore& ground,
                              TimePoint now, std::uint16_t first_arc = 0,
                              std::optional<std::uint16_t> extra_age = std::nullopt) const {
        const auto floor = ThingFooting::at(books(), move.position(), ground, meshes_.get());
        const auto footing = HeightRules::after(who, move, floor, now, first_arc, extra_age);
        if (!footing || !walls_.let_on(who, move, now, books(), [&](const land::PlacedThing& placed) {
                return things_.may_pass(visitors_.at(who.peer()), placed);
            })) {
            return false;
        }
        who.set_footing(*footing);
        return true;
    }
    [[nodiscard]] bool carries_out(const land::OperatorOrder& order) { return records_.carries_out(order); }
    [[nodiscard]] bool finish(std::chrono::milliseconds timeout) { return records_.finish(timeout); }

private:
    /// Each player's turn comes once in this many steps.
    static constexpr std::size_t kStepsBetweenTurns = 8;
    /// In a world with 30 steps a second.
    static constexpr float kTurnsPerSecond = 30.0F / kStepsBetweenTurns;
    static constexpr std::chrono::seconds kTimeBetweenRefusals{3};

    [[nodiscard]] BorderGuard guard_for(const LandVisitor& visitor) const {
        return {records_.office().permissions(), visitor.person, records_.real_time()};
    }

    [[nodiscard]] std::optional<AreaId> closed_at(const wire::WorldPosition& place,
                                                  const LandVisitor& visitor, LandStore& ground) {
        const auto guard = guard_for(visitor);
        const auto closed = guard.closed_at(place, 0.0F);
        // Finding the ground takes longer than asking for the land.
        const auto height = closed ? ground.known_height_at(place) : std::nullopt;
        return height ? guard.closed_at(place, height_of(place) - *height) : closed;
    }

    template <typename Transport>
    void settle(net::ITransport<Transport>& transport, Orders& orders) {
        for (const auto& [ticket, outcome] : records_.office().settle()) {
            orders.stored.push_back(outcome ? std::optional{*outcome} : std::nullopt);
            news_.note(orders.stored.back(), books());
            if (outcome) {
                thing_news_.note(*outcome, records_.books());
            } else if (outcome.refusal() == land::Refusal::Overtaken) {
                thing_news_.start_over();
            }
            auto answer = requests_.answer_for(ticket, outcome);
            if (!answer) {
                answer = things_.answer_for(ticket, outcome);
            }
            if (answer) {
                transport.send(answer->to, answer->packet);
            }
        }
    }

    template <typename Transport>
    void say_refused(net::ITransport<Transport>& transport, PeerId peer, LandVisitor& visitor,
                     AreaId area, TimePoint now) {
        if (now >= visitor.next_refusal_at) {
            visitor.next_refusal_at = now + kTimeBetweenRefusals;
            transport.send(peer, packets::VWEntryRefusedPacket{area});
        }
    }

    template <typename Transport>
    void attend(net::ITransport<Transport>& transport, const PlayerSession& session,
                LandStore& ground, TimePoint now, Orders& orders) {
        const auto peer = session.peer();
        auto& visitor = visitors_.at(peer);
        const auto is_guest = visitor.person == PersonId{};
        if (!is_guest && !records_.is_welcome(visitor.person, records_.real_time())) {
            if (visitor.removed_and_gone_by.value_or(now) <= now) {
                orders.end_visits.push_back(peer);
            }
            return;
        }
        const auto guard = guard_for(visitor);
        news_.tell(transport, session, visitor, books(), guard, now);

        const auto& place = session.avatar().position();
        thing_news_.tell(transport, peer, visitor.person, visitor.things, place, books());
        const auto closed = closed_at(place, visitor, ground);
        if (!closed) {
            visitor.leaves_by.reset();
            return;
        }
        say_refused(transport, peer, visitor, *closed, now);
        if (!visitor.leaves_by) {
            visitor.leaves_by = now + rules_.time_to_leave;
        } else if (now >= *visitor.leaves_by) {
            visitor.leaves_by.reset();
            orders.put_out.push_back({.peer = peer, .to = guard.way_out(place)});
        }
    }

    OwnershipRules rules_;
    LandRecords<Store> records_;
    RequestDesk<Store> requests_;
    ThingDesk<Store> things_;
    LandNews news_;
    ThingNews thing_news_;
    ThingWalls walls_;
    std::shared_ptr<loose::ModelMeshBank> meshes_;
    std::map<PeerId, LandVisitor> visitors_;
    std::vector<std::pair<PeerId, AreaId>> refused_;
    std::size_t step_ = 0;
};

}  // namespace vw::server
