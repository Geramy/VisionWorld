#pragma once

#include <VWLand/Access/PermissionResolver.hpp>
#include <VWLand/Office/OperatorCommands.hpp>
#include <VWLand/Storage/ILandStore.hpp>

#include <concepts>
#include <cstdint>
#include <type_traits>

namespace vw::land {

/// The one place where land changes. Each request is looked at, stored and made true
/// before the next, so of two people who want the same, the first gets it and the
/// second is refused.
template <typename Store>
    requires std::derived_from<Store, ILandStore<Store>>
class LandOffice {
public:
    /// `stored` is what the store loaded for this `server`.
    LandOffice(Store& store, const LandChanges& stored, std::uint16_t server)
        : store_(store), ids_(server) {
        books_.apply(stored);
        ids_.continue_after(stored.last_id);
    }

    // The permissions look into the books.
    LandOffice(const LandOffice&) = delete;
    LandOffice& operator=(const LandOffice&) = delete;

    /// Carries out a request, such as `run(ann, now, &AreaCommands::claim, place, name)`.
    /// Returns what changed, or why nothing did.
    template <typename Desk, typename... Wanted, typename... Given>
    Outcome<LandChanges> run(PersonId by, Time now,
                             Outcome<LandChanges> (Desk::*command)(Wanted...) const,
                             const Given&... given) {
        static_assert(!std::is_same_v<Desk, OperatorCommands>, "use operate()");
        const auto* person = books_.people.people().find(by);
        if (person == nullptr) {
            return Refusal::NoSuchPerson;
        }
        if (person->is_suspended(now)) {
            return Refusal::Suspended;
        }
        return keep((Desk{Commands{books_, ids_, by, now}}.*command)(given...));
    }

    /// The same for the operator of the world.
    template <typename... Wanted, typename... Given>
    Outcome<LandChanges> operate(Time now,
                                 Outcome<LandChanges> (OperatorCommands::*command)(Wanted...) const,
                                 const Given&... given) {
        return keep((OperatorCommands{Commands{books_, ids_, PersonId{}, now}}.*command)(given...));
    }

    [[nodiscard]] const LandBooks& books() const { return books_; }
    [[nodiscard]] const PermissionResolver& permissions() const { return permissions_; }

private:
    Outcome<LandChanges> keep(Outcome<LandChanges> outcome) {
        if (!outcome) {
            return outcome;
        }
        outcome->last_id = ids_.last();
        if (!store_.commit(*outcome)) {
            return Refusal::NotStored;
        }
        books_.apply(*outcome);
        return outcome;
    }

    Store& store_;
    IdSource ids_;
    LandBooks books_;
    PermissionResolver permissions_{books_.land, books_.regions, books_.people, books_.access};
};

}  // namespace vw::land
