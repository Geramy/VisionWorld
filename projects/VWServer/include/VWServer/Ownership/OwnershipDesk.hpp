#pragma once

#include <VWLand/Storage/MemoryLandStore.hpp>
#include <VWServer/Land/LandStore.hpp>
#include <VWServer/Ownership/BorderGuard.hpp>
#include <VWServer/Ownership/LandDeeds.hpp>
#include <VWServer/Ownership/LandInspector.hpp>
#include <VWServer/Ownership/LandNews.hpp>
#include <VWServer/Ownership/LandRecords.hpp>
#include <VWServer/Ownership/LandVisitor.hpp>
#include <VWServer/Ownership/OwnershipRules.hpp>
#include <VWServer/Ownership/WaitingRequests.hpp>
#include <VWServer/Presence/ArrivalLimit.hpp>
#include <VWServer/World/SessionTable.hpp>
#include <VWShared/Net/ITransport.hpp>
#include <VWShared/Packets/Land/VWEntryRefusedPacket.hpp>
#include <VWShared/Packets/Land/VWLandAnswerPacket.hpp>
#include <VWShared/Packets/Land/VWLandFactsPacket.hpp>
#include <VWShared/Packets/Land/VWLandQuestionPacket.hpp>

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
    /// have the city with the spawn.
    OwnershipDesk(std::shared_ptr<Store> store, const OwnershipRules& rules,
                  const wire::WorldPosition& spawn)
        : rules_(rules),
          kept_for_all_(land::CityPlace::containing(spawn)),
          records_(std::move(store), rules),
          news_(records_.books()),
          request_limit_(rules.requests_in_a_row, rules.time_per_request),
          question_limit_(rules.questions_in_a_row, rules.time_per_question) {}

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

    /// Takes a packet with a land::LandRequest, GroupRequest or FriendRequest. Empty when the answer comes
    /// later, from `step`.
    template <typename Request>
    [[nodiscard]] std::optional<packets::VWLandAnswerPacket> ask(PeerId peer, const Request& packet,
                                                                 TimePoint now) {
        const auto& deed = packet.deed();
        const auto ticket = [&]() -> land::Outcome<land::Ticket> {
            const auto& visitor = visitors_.at(peer);
            if (visitor.person == PersonId{}) {
                return land::Refusal::NoSuchPerson;
            }
            const auto who = std::to_string(static_cast<std::uint64_t>(visitor.person));
            if (!request_limit_.allows(who, now)) {
                return land::Refusal::TooOften;
            }
            if (wants_what_is_kept(deed)) {
                return land::Refusal::KeptForAll;
            }
            Deeds deeds{records_.office(), {visitor.person, visitor.device}, records_.real_time()};
            return deeds.carry_out(deed);
        }();
        if (!ticket) {
            return packets::VWLandAnswerPacket::refused(packet.request(), ticket.refusal());
        }
        waiting_.add(*ticket, peer, packet.request(), Deeds::made_by(deed));
        return std::nullopt;
    }
    /// Empty for someone who asks too often.
    [[nodiscard]] std::optional<packets::VWLandFactsPacket> ask(
        PeerId peer, const packets::VWLandQuestionPacket& packet, TimePoint now) {
        if (!question_limit_.allows(std::to_string(static_cast<std::uint64_t>(peer)), now)) {
            return std::nullopt;
        }
        const auto& visitor = visitors_.at(peer);
        const land::Asker asker{visitor.person, visitor.device};
        const LandInspector inspector{records_.office(), asker, records_.real_time()};
        return packets::VWLandFactsPacket{
            packet.request(), inspector.look_at(packet.city(), packet.tile(), kept_for_all_)};
    }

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

    /// Waits until everything is stored. False when that takes too long.
    [[nodiscard]] bool finish(std::chrono::milliseconds timeout) {
        return records_.finish(timeout);
    }

private:
    using Office = typename LandRecords<Store>::Office;
    using Deeds = LandDeeds<Office>;

    /// Each player's turn comes once in this many steps.
    static constexpr std::size_t kStepsBetweenTurns = 8;
    static constexpr std::chrono::seconds kTimeBetweenRefusals{3};

    [[nodiscard]] bool wants_what_is_kept(const land::LandRequest& deed) const {
        const auto* claim = std::get_if<land::ClaimCity>(&deed);
        return claim != nullptr && claim->place == kept_for_all_;
    }
    [[nodiscard]] static bool wants_what_is_kept(const auto&) { return false; }

    [[nodiscard]] BorderGuard guard_for(const LandVisitor& visitor) const {
        return {records_.office().permissions(), visitor.person, records_.real_time()};
    }

    [[nodiscard]] std::optional<AreaId> closed_at(const wire::WorldPosition& place,
                                                  const LandVisitor& visitor, LandStore& ground) {
        const auto guard = guard_for(visitor);
        const auto closed = guard.closed_at(place, 0.0F);
        // Finding the ground takes longer than asking for the land.
        const auto height = closed ? ground.known_height_at(place) : std::nullopt;
        return height ? guard.closed_at(place, place.local().y() - *height) : closed;
    }

    template <typename Transport>
    void settle(net::ITransport<Transport>& transport, Orders& orders) {
        for (const auto& [ticket, outcome] : records_.office().settle()) {
            orders.stored.push_back(outcome ? std::optional{*outcome} : std::nullopt);
            news_.note(orders.stored.back(), books());
            if (const auto answer = waiting_.take(ticket, outcome)) {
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
            orders.end_visits.push_back(peer);
            return;
        }
        const auto guard = guard_for(visitor);
        news_.tell(transport, session, visitor, books(), guard, now);

        const auto& place = session.avatar().position();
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
    land::CityPlace kept_for_all_;
    LandRecords<Store> records_;
    LandNews news_;
    ArrivalLimit request_limit_;
    ArrivalLimit question_limit_;
    std::map<PeerId, LandVisitor> visitors_;
    WaitingRequests<typename Deeds::Made> waiting_;
    std::vector<std::pair<PeerId, AreaId>> refused_;
    std::size_t step_ = 0;
};

}  // namespace vw::server
