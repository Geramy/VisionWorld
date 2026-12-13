#pragma once

#include <VWClient/Map/MapDesk.hpp>
#include <VWClient/Net/WorldConnection.hpp>
#include <VWClientCore/Waypoints/Waypoint.hpp>

#include <optional>
#include <vector>

namespace vw::client {

/// Knows all places in the world that the player may want a sign to.
class WaypointPlaces {
public:
    struct Found {
        std::vector<Waypoint> places;
        /// The one that the player is led to.
        std::optional<Waypoint::Id> goal;
    };

    /// Both must outlive this.
    WaypointPlaces(WorldConnection& connection, MapDesk& maps) : connection_(connection), maps_(maps) {}

    /// For a player who stands at `here`.
    [[nodiscard]] Found find(const wire::WorldPosition& here);

private:
    [[nodiscard]] std::vector<Waypoint> all(const wire::WorldPosition& here) const;
    void add_friends(std::vector<Waypoint>& places, const wire::WorldPosition& here) const;
    /// The goal is where the mark is. Adds the mark itself where nothing else is.
    [[nodiscard]] std::optional<Waypoint::Id> find_goal(std::vector<Waypoint>& places);

    WorldConnection& connection_;
    MapDesk& maps_;
    /// Of the last time, unless that was a mere mark.
    std::optional<Waypoint::Id> goal_;
};

}  // namespace vw::client
