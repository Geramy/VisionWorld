#pragma once

#include <VWLand/Office/Commands.hpp>
#include <VWLand/Regions/RegionRules.hpp>

#include <string>
#include <vector>

namespace vw::land {

/// What the leaders of cities do about their states and countries.
class RegionCommands {
public:
    using Result = Commands::Result;

    explicit RegionCommands(const Commands& base)
        : base_(base), rules_(base.books.land, base.books.regions, base.ids) {}

    [[nodiscard]] Result found(AreaId member, const std::string& name) const;
    [[nodiscard]] Result invite(AreaId region, const std::vector<AreaId>& members) const;
    [[nodiscard]] Result accept(AreaId region, AreaId member) const;
    [[nodiscard]] Result leave(AreaId member) const;
    [[nodiscard]] Result split(AreaId member, const std::vector<AreaId>& others,
                               const std::string& name) const;
    [[nodiscard]] Result merge(AreaId region, AreaId from) const;

private:
    [[nodiscard]] LandOwner party(AreaId area) const;
    [[nodiscard]] Result done(Outcome<Changes<Region>> outcome, AreaId about) const;

    Commands base_;
    RegionRules rules_;
};

}  // namespace vw::land
