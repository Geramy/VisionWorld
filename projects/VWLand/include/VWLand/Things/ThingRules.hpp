#pragma once

#include <VWLand/Access/PermissionResolver.hpp>
#include <VWLand/Core/Outcome.hpp>
#include <VWLand/People/People.hpp>
#include <VWLand/Things/ThingBook.hpp>
#include <VWLand/Things/ThingLimits.hpp>

#include <optional>

namespace vw::land {

/// Who may put, change and remove things on which land. The owner of a thing is always
/// asked about it, the owner of the land only about what comes to stand on it. Someone whose
/// things are hidden can only take them away.
class ThingRules {
public:
    ThingRules(const LandMap& land, const People& people, const ThingBook& book,
               const PermissionResolver& permissions, const ThingLimits& limits)
        : land_(land), people_(people), book_(book), permissions_(permissions), limits_(limits) {}

    /// What a person wants to be there.
    struct Wish {
        PersonId by{};
        things::ThingForm form;
        things::ThingPose pose;
        /// From the ground under its middle to its highest corner.
        float highest_metres = 0.0F;
        Time now;
    };

    /// Empty when a new thing may stand there.
    [[nodiscard]] std::optional<Refusal> objection_to(const Wish& wish, const City& city) const;
    /// Empty when `placed` may become that. It stays in its city.
    [[nodiscard]] std::optional<Refusal> objection_to(const Wish& wish,
                                                      const PlacedThing& placed) const;
    /// Empty when `by` may take it away.
    [[nodiscard]] std::optional<Refusal> objection_to_removal(PersonId by,
                                                              const PlacedThing& placed,
                                                              Time now) const;

private:
    [[nodiscard]] std::optional<Refusal> objection(const Wish& wish, const City& city,
                                                   Action action, const PlacedThing* before) const;
    /// On every piece of land under it.
    [[nodiscard]] bool may(PersonId person, Action action, const City& city, const Tile& low,
                           const Tile& high, Time now) const;
    [[nodiscard]] bool has_room(const Wish& wish, AreaId city, const PlacedThing* before) const;

    const LandMap& land_;
    const People& people_;
    const ThingBook& book_;
    const PermissionResolver& permissions_;
    ThingLimits limits_;
};

}  // namespace vw::land
