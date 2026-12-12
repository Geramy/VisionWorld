#include <VWLand/Areas/PublicAccess.hpp>

#include <algorithm>

namespace vw::land {

PublicAccess::PublicAccess(const CityGround& ground, const std::vector<LandArea>& changed) {
    TileSet roads;
    const auto add = [&](const LandArea& area) {
        auto& land = land_[area.owner];
        land = land | area.tiles;
        if (area.is_road) {
            roads = roads | area.tiles;
        }
    };
    for (const auto* area : ground.areas()) {
        if (std::ranges::find(changed, area->id, &LandArea::id) == changed.end()) {
            add(*area);
        }
    }
    std::ranges::for_each(changed, add);
    const auto edge = TileSet::city_edge();
    ways_in_ = edge | roads.reached_from(edge).grown();
}

bool PublicAccess::reaches(const TileSet& land) const {
    return land.reached_from(ways_in_) == land;
}

bool PublicAccess::reaches_land_of(const std::optional<LandOwner>& owner) const {
    const auto found = land_.find(owner);
    return found == land_.end() || reaches(found->second);
}

bool PublicAccess::reaches_everyone() const {
    return std::ranges::all_of(land_, [&](const auto& owned) { return reaches(owned.second); });
}

}  // namespace vw::land
