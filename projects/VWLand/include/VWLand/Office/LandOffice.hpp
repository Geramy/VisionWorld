#pragma once

#include <VWLand/Office/Asker.hpp>
#include <VWLand/Office/LandLedger.hpp>
#include <VWLand/Office/OperatorCommands.hpp>
#include <VWLand/Storage/ILandJournal.hpp>
#include <VWLand/Things/ThingsHome.hpp>

#include <concepts>
#include <cstdint>
#include <deque>
#include <memory>
#include <optional>
#include <type_traits>
#include <utility>
#include <vector>

namespace vw::land {

/// Stands for a change until it is stored.
enum class Ticket : std::uint64_t {};

/// The one place where land changes. Each request is checked against all that came
/// before it, so of two people who want the same, the first gets it and the second is
/// refused. A change is true, for players and for permissions, once it is stored.
template <typename Journal>
    requires std::derived_from<Journal, ILandJournal<Journal>>
class LandOffice {
public:
    /// What became of a change.
    struct Settled {
        Ticket ticket{};
        Outcome<LandChanges> outcome;
    };

    /// `stored` is what the store loaded for this `server`. See City for `ground`.
    LandOffice(Journal& journal, const LandChanges& stored, std::uint16_t server,
               const FreeCities& free_cities = {}, std::uint16_t ground = 1,
               const ThingLimits& things = {})
        : journal_(journal),
          ids_(server),
          free_cities_(free_cities),
          ground_(ground),
          things_(things),
          ledger_(std::make_unique<LandLedger>(stored)) {
        ids_.continue_after(stored.last_id);
    }

    /// Takes a request, such as `run(ann, now, &AreaCommands::claim, place, name)`.
    /// Returns a ticket that `settle` will name, or why the request is refused.
    template <typename Desk, typename... Wanted, typename... Given>
    Outcome<Ticket> run(const Asker& by, Time now,
                        Outcome<LandChanges> (Desk::*command)(Wanted...) const,
                        const Given&... given) {
        static_assert(!std::is_same_v<Desk, OperatorCommands>, "use operate()");
        if (const auto refusal = refusal_for(by, now)) {
            return *refusal;
        }
        return carry_out(by, now, command, given...);
    }

    /// Why `run` would refuse the same now. Nothing happens.
    template <typename Desk, typename... Wanted, typename... Given>
    [[nodiscard]] std::optional<Refusal> refusal_of(
        const Asker& by, Time now, Outcome<LandChanges> (Desk::*command)(Wanted...) const,
        const Given&... given) const {
        if (const auto refusal = refusal_for(by, now)) {
            return refusal;
        }
        auto unused_ids = ids_;
        const auto outcome = (Desk{Commands{ledger_->draft(), unused_ids, free_cities_, by.person,
                                            by.device, now, ground_, things_}}.*command)(given...);
        return outcome ? std::nullopt : std::optional{outcome.refusal()};
    }

    /// The same for the operator of the world.
    template <typename... Wanted, typename... Given>
    Outcome<Ticket> operate(Time now, Outcome<LandChanges> (OperatorCommands::*command)(Wanted...) const,
                            const Given&... given) {
        return carry_out(Asker{PersonId{}}, now, command, given...);
    }

    /// The changes that were stored since the last call, which are true from now on, and
    /// those that could not be. Call it every tick.
    [[nodiscard]] std::vector<Settled> settle() {
        std::vector<Settled> settled;
        for (auto& finished : journal_.take_finished()) {
            if (finished.result == Saving::Saved) {
                settled.push_back({take_ticket(), *ledger_->confirm()});
                continue;
            }
            const auto is_overtaken = finished.result == Saving::Overtaken;
            settled.push_back({take_ticket(), is_overtaken ? Refusal::Overtaken : Refusal::NotStored});
            while (!tickets_.empty()) {
                settled.push_back({take_ticket(), Refusal::NotStored});
            }
            if (finished.fresh) {
                ledger_ = std::move(finished.fresh);
            } else {
                ledger_->give_up();
            }
            journal_.restart();
            break;
        }
        return settled;
    }

    /// Also finds a newcomer who is not stored yet. Requests of theirs are stored after
    /// them, so they need not wait.
    [[nodiscard]] std::optional<PersonId> person_with(const PersonKey& key) const {
        return ledger_->draft().people.person_with(key);
    }
    /// Null when there is no such person, counting newcomers too.
    [[nodiscard]] const Person* person(PersonId id) const {
        return ledger_->draft().people.people().find(id);
    }

    /// All that is stored. The reference holds until the next `settle`.
    [[nodiscard]] const LandBooks& books() const { return ledger_->stored(); }
    /// The reference holds until the next `settle`.
    [[nodiscard]] const PermissionResolver& permissions() const { return ledger_->permissions(); }

private:
    [[nodiscard]] std::optional<Refusal> refusal_for(const Asker& by, Time now) const {
        const auto* asking = person(by.person);
        if (asking == nullptr) {
            return Refusal::NoSuchPerson;
        }
        return asking->is_suspended(now) ? std::optional{Refusal::Suspended} : std::nullopt;
    }

    template <typename Desk, typename... Wanted, typename... Given>
    Outcome<Ticket> carry_out(const Asker& by, Time now,
                              Outcome<LandChanges> (Desk::*command)(Wanted...) const,
                              const Given&... given) {
        if (!journal_.has_room()) {
            return Refusal::Busy;
        }
        auto outcome = (Desk{Commands{ledger_->draft(), ids_, free_cities_, by.person, by.device,
                                      now, ground_, things_}}.*command)(given...);
        if (!outcome) {
            return outcome.refusal();
        }
        ThingsHome{ledger_->draft()}.follow(*outcome);
        outcome->things_before = ledger_->draft().things.things().undo_of(outcome->things).put;
        outcome->last_id = ids_.last();
        const auto change = std::make_shared<const LandChanges>(std::move(*outcome));
        ledger_->add(change);
        journal_.add(change);
        tickets_.push_back(Ticket{++last_ticket_});
        return tickets_.back();
    }

    [[nodiscard]] Ticket take_ticket() {
        const auto ticket = tickets_.front();
        tickets_.pop_front();
        return ticket;
    }

    Journal& journal_;
    IdSource ids_;
    FreeCities free_cities_;
    std::uint16_t ground_;
    ThingLimits things_;
    std::unique_ptr<LandLedger> ledger_;
    /// One for each change that waits, oldest first.
    std::deque<Ticket> tickets_;
    std::uint64_t last_ticket_ = 0;
};

}  // namespace vw::land
