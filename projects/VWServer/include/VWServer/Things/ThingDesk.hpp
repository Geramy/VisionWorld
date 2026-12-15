#pragma once

#include <VWLand/Office/ThingCommands.hpp>
#include <VWServer/Ownership/LandRecords.hpp>
#include <VWServer/Ownership/LandVisitor.hpp>
#include <VWServer/Ownership/WaitingRequests.hpp>
#include <VWServer/Presence/ArrivalLimit.hpp>
#include <VWServer/Things/BuildingRules.hpp>
#include <VWServer/Things/ThingSurvey.hpp>
#include <VWShared/Packets/Objects/VWThingRequestPacket.hpp>

#include <cstdint>
#include <optional>
#include <string>

namespace vw::server {

/// Takes what visitors want to do with things on land.
template <typename Store>
class ThingDesk {
public:
    ThingDesk(LandRecords<Store>& records, const BuildingRules& rules)
        : records_(records),
          rules_(rules),
          limit_(rules.requests_in_a_row, rules.time_per_request) {}

    /// `from` is where the player stands. Empty when the answer comes later, from
    /// `answer_for`.
    [[nodiscard]] std::optional<packets::VWLandAnswerPacket> ask(
        PeerId peer, const LandVisitor& visitor, const packets::VWThingRequestPacket& packet,
        const wire::WorldPosition& from, const LandStore& ground, TimePoint now) {
        const auto ticket = take(visitor, packet.deed(), {ground, from, rules_.reach_metres}, now);
        if (!ticket) {
            return packets::VWLandAnswerPacket::refused(packet.request(), ticket.refusal());
        }
        waiting_.add(*ticket, peer, packet.request(), &made_by);
        return std::nullopt;
    }

    /// Empty when what was settled is not about things.
    [[nodiscard]] auto answer_for(land::Ticket ticket,
                                  const land::Outcome<land::LandChanges>& outcome) {
        return waiting_.take(ticket, outcome);
    }

    /// True for what need not stop the visitor: they may move it themselves, they cannot see
    /// it, or it is so new that they may not have heard of it.
    [[nodiscard]] bool may_pass(const LandVisitor& visitor, const land::PlacedThing& placed) const {
        const auto now = records_.real_time();
        const auto& told = visitor.things.squares;
        const auto square =
            told.find(things::ThingSquare::containing(placed.place, placed.thing.pose.place));
        return placed.thing.hold != things::Hold::Fixed || square == told.end() ||
               square->second.edition == 0 || !records_.books().shows(placed) ||
               now - placed.placed_at < rules_.time_to_hear ||
               !records_.office().refusal_of({visitor.person, visitor.device}, now,
                                             &land::ThingCommands::change_held, placed.key(),
                                             placed.thing.form, placed.thing.pose, 0.0F,
                                             placed.thing.hold, placed.thing.interactable,
                                             placed.thing.collision);
    }

private:
    using Result = land::Outcome<land::Ticket>;

    /// The id of a new thing, or 0.
    [[nodiscard]] static std::uint64_t made_by(const land::LandChanges& changes) {
        const auto is_new = !changes.things.put.empty() && changes.things_before.empty();
        return is_new ? static_cast<std::uint64_t>(changes.things.put.front().key()) : 0;
    }

    [[nodiscard]] Result take(const LandVisitor& visitor, const things::ThingRequest& deed,
                              const ThingSurvey& survey, TimePoint now) {
        if (visitor.person == PersonId{}) {
            return land::Refusal::NoSuchPerson;
        }
        if (!limit_.allows(std::to_string(static_cast<std::uint64_t>(visitor.person)), now)) {
            return land::Refusal::TooOften;
        }
        const land::Asker by{visitor.person, visitor.device};
        return std::visit([&](const auto& wish) { return carry_out(by, wish, survey); }, deed);
    }

    [[nodiscard]] Result carry_out(const land::Asker& by, const things::PlaceThing& wish,
                                   const ThingSurvey& survey) {
        const auto highest = survey.highest_metres(wish.city, wish.form, wish.pose);
        return highest ? run(by, &land::ThingCommands::place_held, wish.city, wish.form, wish.pose,
                             *highest, wish.hold, wish.interactable, wish.collision)
                       : Result{highest.refusal()};
    }
    [[nodiscard]] Result carry_out(const land::Asker& by, const things::ChangeThing& wish,
                                   const ThingSurvey& survey) {
        const auto* placed = records_.books().things.things().find(wish.thing);
        if (placed == nullptr) {
            return land::Refusal::NoSuchThing;
        }
        const auto highest = survey.highest_metres(placed->place, wish.form, wish.pose);
        return highest ? run(by, &land::ThingCommands::change_held, wish.thing, wish.form, wish.pose,
                             *highest, wish.hold, wish.interactable, wish.collision)
                       : Result{highest.refusal()};
    }
    [[nodiscard]] Result carry_out(const land::Asker& by, const things::RemoveThing& wish,
                                   const ThingSurvey&) {
        return run(by, &land::ThingCommands::remove, wish.thing);
    }

    template <typename Command, typename... Given>
    [[nodiscard]] Result run(const land::Asker& by, Command command, const Given&... given) {
        return records_.office().run(by, records_.real_time(), command, given...);
    }

    LandRecords<Store>& records_;
    BuildingRules rules_;
    ArrivalLimit limit_;
    WaitingRequests<std::uint64_t (*)(const land::LandChanges&)> waiting_;
};

}  // namespace vw::server
