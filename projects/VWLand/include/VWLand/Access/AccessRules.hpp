#pragma once

#include <VWLand/Access/PermissionResolver.hpp>
#include <VWLand/Core/Outcome.hpp>

#include <optional>

namespace vw::land {

/// Who may change the access list of an area. The owner may give every right. A
/// manager only gives and takes what they hold themselves, and never the rights to
/// manage or to hand things on.
class AccessRules {
public:
    using Result = Outcome<Changes<AccessList>>;

    AccessRules(const LandMap& land, const RegionMap& regions, const People& people,
                const AccessBook& access)
        : land_(land),
          regions_(regions),
          people_(people),
          access_(access),
          resolver_(land, regions, people, access) {}

    /// Replaces what the subject had here. No actions at all takes everything away.
    [[nodiscard]] Result give(PersonId by, AreaId area, const Subject& to, const Grant& grant,
                              Time now) const;

    /// A ban from a city holds on all of its land, also on parcels of others.
    [[nodiscard]] Result ban(PersonId by, AreaId area, PersonId person, const Term& term,
                             Time now) const;
    [[nodiscard]] Result unban(PersonId by, AreaId area, PersonId person, Time now) const;

private:
    /// What `by` may give on the area. Refused when that is nothing.
    [[nodiscard]] Outcome<ActionSet> givable_by(PersonId by, AreaId area, Time now) const;
    [[nodiscard]] std::optional<Refusal> missing(const Subject& subject) const;
    [[nodiscard]] AccessList editable(AreaId area, Time now) const;

    const LandMap& land_;
    const RegionMap& regions_;
    const People& people_;
    const AccessBook& access_;
    PermissionResolver resolver_;
};

}  // namespace vw::land
