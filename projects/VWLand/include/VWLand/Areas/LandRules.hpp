#pragma once

#include <VWLand/Areas/AreaChanges.hpp>
#include <VWLand/Areas/Claim.hpp>
#include <VWLand/Areas/FreeCities.hpp>
#include <VWLand/Areas/LandMap.hpp>
#include <VWLand/Core/IdSource.hpp>
#include <VWLand/Core/Outcome.hpp>

#include <optional>
#include <string>
#include <vector>

namespace vw::land {

/// What may happen to land. Every function only says what would change; nothing
/// is changed until the map applies it. `by` is who acts: a person, or the group
/// that a person has proven to speak for.
class LandRules {
public:
    LandRules(const LandMap& map, IdSource& ids) : map_(map), ids_(ids) {}

    /// Takes a whole city that nobody owns. Vacant parcels in it come along.
    [[nodiscard]] Outcome<AreaChanges> claim(const Claim& claim,
                                             const FreeCities& limits = {}) const;

    /// Makes `piece` a parcel of its own, last in the changes. It has the same owner.
    [[nodiscard]] Outcome<AreaChanges> split(const LandOwner& by, AreaId area,
                                             const TileSet& piece) const;

    /// Adds `other` to `area`. When one of them is the city, that is what remains.
    [[nodiscard]] Outcome<AreaChanges> merge(const LandOwner& by, AreaId area, AreaId other) const;

    [[nodiscard]] Outcome<AreaChanges> transfer(const LandOwner& by, AreaId area,
                                                const LandOwner& to) const;

    /// Marks land as for sale. `nullopt` takes the mark away.
    [[nodiscard]] Outcome<AreaChanges> offer(const LandOwner& by, AreaId area,
                                             const std::optional<Offer>& offer) const;

    /// Opens an area to everyone for good, or closes it when nobody needs it.
    [[nodiscard]] Outcome<AreaChanges> set_road(const LandOwner& by, AreaId area,
                                                bool is_road) const;

    [[nodiscard]] Outcome<AreaChanges> set_limits(const LandOwner& by, AreaId city,
                                                  const CityLimits& limits) const;

    [[nodiscard]] Outcome<AreaChanges> rename(const LandOwner& by, AreaId city,
                                              const std::string& name) const;

    /// Gives land up. A parcel becomes part of its city again, whoever holds that. What is
    /// left of a city waits for someone to claim it, and the whole city is free when
    /// nobody owns anything in it any more. Refused for a parcel in a city of `by`, which
    /// they would not lose.
    [[nodiscard]] Outcome<AreaChanges> let_go(const LandOwner& by, AreaId area) const;

    /// The land of owners who are no more. It stays as it is with nobody to own it,
    /// and a city without any owner left is free to claim again.
    [[nodiscard]] AreaChanges vacate(const std::vector<LandOwner>& gone) const;

private:
    [[nodiscard]] std::optional<Refusal> limit_on(const Claim& claim,
                                                  const FreeCities& limits) const;
    [[nodiscard]] Outcome<const LandArea*> owned(const LandOwner& by, AreaId area) const;
    /// Empty `to` stands for a stranger with no land nearby.
    [[nodiscard]] bool can_change_hands(const LandArea& area,
                                        const std::optional<LandOwner>& to) const;

    const LandMap& map_;
    IdSource& ids_;
};

}  // namespace vw::land
