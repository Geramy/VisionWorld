#pragma once

#include <VWLand/Areas/CityGround.hpp>

#include <map>
#include <optional>
#include <vector>

namespace vw::land {

/// Whether people can walk to the land of a city without crossing someone else's:
/// from the edge of the city, or from a public road that leads there.
class PublicAccess {
public:
    /// The city as it would be with `changed` in place of the areas with those ids.
    PublicAccess(const CityGround& ground, const std::vector<LandArea>& changed);

    [[nodiscard]] bool reaches(const TileSet& land) const;
    /// True when all land of `owner` can be reached.
    [[nodiscard]] bool reaches_land_of(const std::optional<LandOwner>& owner) const;
    [[nodiscard]] bool reaches_everyone() const;

private:
    std::map<std::optional<LandOwner>, TileSet> land_;
    /// The edge of the city, the roads that lead there, and the tiles beside them.
    TileSet ways_in_;
};

}  // namespace vw::land
