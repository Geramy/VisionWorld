#include <VWClientCore/Waypoints/LandWaypoints.hpp>

#include <algorithm>
#include <cmath>
#include <limits>

namespace vw::client {
namespace {

struct Spot {
    float x = 0.0F;
    float z = 0.0F;
};

Spot middle_of(const land::Tile& tile) {
    constexpr auto kSize = static_cast<float>(land::Tile::kSizeMetres);
    return {(static_cast<float>(tile.x) + 0.5F) * kSize, (static_cast<float>(tile.z) + 0.5F) * kSize};
}

float metres_between(const Spot& a, const Spot& b) { return std::hypot(a.x - b.x, a.z - b.z); }

/// The tile nearest to the middle of all, as that may lie outside of land with a bend.
Spot middle_of(const land::TileSet& tiles) {
    Spot sum;
    tiles.for_each([&](const land::Tile& tile) {
        const auto spot = middle_of(tile);
        sum = {sum.x + spot.x, sum.z + spot.z};
    });
    const auto count = static_cast<float>(tiles.size());
    const Spot middle{sum.x / count, sum.z / count};

    Spot best;
    auto nearest = std::numeric_limits<float>::max();
    tiles.for_each([&](const land::Tile& tile) {
        const auto spot = middle_of(tile);
        if (const auto metres = metres_between(spot, middle); metres < nearest) {
            nearest = metres;
            best = spot;
        }
    });
    return best;
}

WaypointKind kind_of(const land::OwnArea& area) {
    if (area.group) {
        return WaypointKind::Group;
    }
    return area.area == area.city ? WaypointKind::City : WaypointKind::Land;
}

std::string name_of(const land::OwnArea& area, std::span<const land::OwnGroup> groups,
                    const LandWaypoints::CityNames& cities) {
    if (area.group) {
        const auto group = std::ranges::find(groups, *area.group, &land::OwnGroup::group);
        return group != groups.end() ? group->name : "Your group";
    }
    if (area.area != area.city) {
        return "Your land";
    }
    const auto city = cities.find(area.place);
    return city != cities.end() && !city->second.empty() ? city->second : "Your city";
}

}  // namespace

std::vector<Waypoint> LandWaypoints::to(std::span<const land::OwnArea> areas,
                                        std::span<const land::OwnGroup> groups,
                                        const CityNames& cities, const wire::WorldPosition& here) {
    const auto own_city = land::CityPlace::containing(here);
    const auto own_tile = land::Tile::containing(here);
    std::vector<Waypoint> waypoints;
    for (const auto& area : areas) {
        const bool is_here = area.place == own_city && area.tiles.contains(own_tile);
        if (is_here || area.tiles.empty()) {
            continue;
        }
        const auto middle = middle_of(area.tiles);
        waypoints.push_back({.id = {kind_of(area), static_cast<std::uint64_t>(area.area)},
                             .name = name_of(area, groups, cities),
                             .city = {},
                             .place = {area.place.x, area.place.z, wire::Vec3{middle.x, 0.0F, middle.z}}});
    }
    return waypoints;
}

}  // namespace vw::client
