#pragma once

#include <VWLand/Office/LandLedger.hpp>
#include <VWLand/Office/OperatorCommands.hpp>
#include <VWLand/Storage/ILandJournal.hpp>

#include <concepts>
#include <cstdint>
#include <deque>
#include <memory>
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

    /// `stored` is what the store loaded for this `server`.
    LandOffice(Journal& journal, const LandChanges& stored, std::uint16_t server)
        : journal_(journal), ids_(server), ledger_(std::make_unique<LandLedger>(stored)) {
        ids_.continue_after(stored.last_id);
    }

    /// Takes a request, such as `run(ann, now, &AreaCommands::claim, place, name)`.
    /// Returns a ticket that `settle` will name, or why the request is refused.
    template <typename Desk, typename... Wanted, typename... Given>
    Outcome<Ticket> run(PersonId by, Time now,
                        Outcome<LandChanges> (Desk::*command)(Wanted...) const,
                        const Given&... given) {
        static_assert(!std::is_same_v<Desk, OperatorCommands>, "use operate()");
        const auto* person = ledger_->draft().people.people().find(by);
        if (person == nullptr) {
            return Refusal::NoSuchPerson;
        }
        if (person->is_suspended(now)) {
            return Refusal::Suspended;
        }
        return carry_out(by, now, command, given...);
    }

    /// The same for the operator of the world.
    template <typename... Wanted, typename... Given>
    Outcome<Ticket> operate(Time now, Outcome<LandChanges> (OperatorCommands::*command)(Wanted...) const,
                            const Given&... given) {
        return carry_out(PersonId{}, now, command, given...);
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

    /// All that is stored. The reference holds until the next `settle`.
    [[nodiscard]] const LandBooks& books() const { return ledger_->stored(); }
    /// The reference holds until the next `settle`.
    [[nodiscard]] const PermissionResolver& permissions() const { return ledger_->permissions(); }

private:
    template <typename Desk, typename... Wanted, typename... Given>
    Outcome<Ticket> carry_out(PersonId by, Time now,
                              Outcome<LandChanges> (Desk::*command)(Wanted...) const,
                              const Given&... given) {
        if (!journal_.has_room()) {
            return Refusal::Busy;
        }
        auto outcome = (Desk{Commands{ledger_->draft(), ids_, by, now}}.*command)(given...);
        if (!outcome) {
            return outcome.refusal();
        }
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
    std::unique_ptr<LandLedger> ledger_;
    /// One for each change that waits, oldest first.
    std::deque<Ticket> tickets_;
    std::uint64_t last_ticket_ = 0;
};

}  // namespace vw::land
