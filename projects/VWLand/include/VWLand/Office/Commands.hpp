#pragma once

#include <VWLand/Areas/FreeCities.hpp>
#include <VWLand/Core/IdSource.hpp>
#include <VWLand/Core/Outcome.hpp>
#include <VWLand/Office/LandBooks.hpp>
#include <VWLand/Things/ThingLimits.hpp>
#include <VWShared/Core/DeviceKey.hpp>

#include <cstdint>
#include <optional>
#include <utility>

namespace vw::land {

/// What a request starts from: who asks, when, and how things are.
struct Commands {
    using Result = Outcome<LandChanges>;

    /// The party that `by` may act for when it comes to land of `owner`: the group
    /// that `by` is a head of, or else only `by`.
    [[nodiscard]] LandOwner acting_for(const std::optional<LandOwner>& owner) const {
        return owner && books.people.speaks_for(by, *owner) ? *owner : LandOwner{by};
    }

    template <typename Id>
    [[nodiscard]] LandChanges logged(LandChanges changes, Deed deed, Id about) const {
        changes.log.push_back(
            {.at = now, .by = by, .deed = deed, .about = static_cast<std::uint64_t>(about)});
        return changes;
    }

    /// A thing that someone else than its owner takes away.
    [[nodiscard]] LandChanges sent_home(ThingId id) const {
        LandChanges changes;
        changes.things.gone.push_back(id);
        changes.sent_home.push_back(id);
        return logged(std::move(changes), Deed::ThingSentHome, id);
    }

    const LandBooks& books;
    IdSource& ids;
    const FreeCities& free_cities;
    PersonId by{};
    std::optional<DeviceKey> device;
    Time now;
    /// The shape of the natural ground at this time, see City.
    std::uint16_t ground = 1;
    ThingLimits things;
};

}  // namespace vw::land
