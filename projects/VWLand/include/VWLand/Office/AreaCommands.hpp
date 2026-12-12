#pragma once

#include <VWLand/Access/AccessRules.hpp>
#include <VWLand/Areas/LandRules.hpp>
#include <VWLand/Office/Commands.hpp>

#include <string>

namespace vw::land {

/// What people do with land and the rights on it, including what follows from it:
/// rights do not pass to a new owner, and a city that changes hands leaves its state.
class AreaCommands {
public:
    using Result = Commands::Result;

    explicit AreaCommands(const Commands& base)
        : base_(base),
          rules_(base.books.land, base.ids),
          access_(base.books.land, base.books.regions, base.books.people, base.books.access) {}

    [[nodiscard]] Result claim(const CityPlace& place, const std::string& name) const;
    /// The new parcel is the last area in the changes. It keeps the rights.
    [[nodiscard]] Result split(AreaId area, const TileSet& piece) const;
    /// What remains allows only what both allowed.
    [[nodiscard]] Result merge(AreaId area, AreaId other) const;
    [[nodiscard]] Result transfer(AreaId area, const LandOwner& to) const;
    [[nodiscard]] Result offer(AreaId area, const std::optional<Offer>& offer) const;
    [[nodiscard]] Result set_road(AreaId area, bool is_road) const;
    [[nodiscard]] Result set_limits(AreaId city, const CityLimits& limits) const;
    [[nodiscard]] Result rename(AreaId city, const std::string& name) const;
    /// For good. The rights on it end too.
    [[nodiscard]] Result let_go(AreaId area) const;

    [[nodiscard]] Result give(AreaId area, const Subject& to, const Grant& grant) const;
    [[nodiscard]] Result ban(AreaId area, PersonId person, const Term& term) const;
    [[nodiscard]] Result unban(AreaId area, PersonId person) const;

private:
    [[nodiscard]] LandOwner party(AreaId area) const;
    [[nodiscard]] Result done(Outcome<AreaChanges> outcome, Deed deed, AreaId area) const;
    [[nodiscard]] Result done(AccessRules::Result outcome, AreaId area) const;

    Commands base_;
    LandRules rules_;
    AccessRules access_;
};

}  // namespace vw::land
