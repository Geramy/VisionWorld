#include <VWClient/Waypoints/WaypointPlaces.hpp>

#include <VWClient/Waypoints/WaypointSettings.hpp>
#include <VWClientCore/Waypoints/LandWaypoints.hpp>
#include <VWNature/Land/UsualWorld.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace vw::client {

WaypointPlaces::Found WaypointPlaces::find(const wire::WorldPosition& here) {
    if (!WaypointSettings::are_shown()) {
        return {};
    }
    auto places = all(here);
    const auto goal = find_goal(places);
    const auto hidden = WaypointSettings::hidden();
    std::erase_if(places, [&](const Waypoint& place) {
        return place.id != goal && (!WaypointSettings::includes(place.id.kind) || hidden.contains(place.id));
    });
    return {std::move(places), goal};
}

std::vector<Waypoint> WaypointPlaces::all(const wire::WorldPosition& here) const {
    const auto& own_land = maps_.own_land();
    LandWaypoints::CityNames cities;
    for (const auto& area : own_land) {
        if (const auto plan = connection_.land_link().city_at(area.place)) {
            cities[area.place] = plan->name;
        }
    }
    auto places = LandWaypoints::to(own_land, connection_.friends()->groups, cities, here);
    add_friends(places, land::CityPlace::containing(here));
    places.push_back({.id = {WaypointKind::Start},
                      .name = "Start",
                      .place = nature::UsualWorld::start(),
                      .reach_metres = 30.0F});
    return places;
}

void WaypointPlaces::add_friends(std::vector<Waypoint>& places, const land::CityPlace& here) const {
    constexpr auto kMiddle = kSectorSizeMetres / 2.0F;
    const auto view = connection_.friends();
    for (const auto& known : view->friends.all().friends) {
        const auto presence = view->friends.presence_of(known.person);
        if (known.state == land::FriendState::Friends && presence.is_online && presence.city &&
            presence.city != here) {
            // The server tells only the city.
            places.push_back({.id = {WaypointKind::Friend, static_cast<std::uint64_t>(known.person)},
                              .name = known.name,
                              .city = presence.city_name,
                              .place = {presence.city->x, presence.city->z, wire::Vec3{kMiddle, 0, kMiddle}}});
        }
    }
}

std::optional<Waypoint::Id> WaypointPlaces::find_goal(std::vector<Waypoint>& places) {
    constexpr float kSamePlaceMetres = 1.0F;
    const auto last = std::exchange(goal_, std::nullopt);
    const auto& mark = maps_.mark();
    if (!mark) {
        return std::nullopt;
    }
    const auto at_mark = [&](const Waypoint& place) {
        const auto way = offset_between(*mark, place.place);
        return std::hypot(way.x(), way.z()) < kSamePlaceMetres;
    };
    if (const auto found = std::ranges::find_if(places, at_mark); found != places.end()) {
        return goal_ = found->id;
    }
    if (last) {
        if (const auto moved = std::ranges::find(places, *last, &Waypoint::id); moved != places.end()) {
            maps_.set_mark(moved->place);
            return goal_ = last;
        }
        // They are there, or the place is no more.
        maps_.set_mark(std::nullopt);
        return std::nullopt;
    }
    places.push_back({.id = {WaypointKind::Marked},
                      .name = "Marked place",
                      .place = *mark,
                      .reach_metres = 8.0F});
    return places.back().id;
}

}  // namespace vw::client
