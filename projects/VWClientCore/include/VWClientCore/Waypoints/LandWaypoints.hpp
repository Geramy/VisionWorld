#pragma once

#include <VWClientCore/Waypoints/Waypoint.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Land/CityPlace.hpp>
#include <VWShared/Land/OwnArea.hpp>
#include <VWShared/Land/OwnGroup.hpp>

#include <map>
#include <span>
#include <string>
#include <vector>

namespace vw::client {

/// Waypoints to the land of a player and their groups. Each lies on the land itself, near its
/// middle, at the height of the sea. Land that the player stands on has none.
struct LandWaypoints {
    using CityNames = std::map<land::CityPlace, std::string>;

    /// `cities` may lack names, as the server tells only about cities near the player.
    [[nodiscard]] static std::vector<Waypoint> to(std::span<const land::OwnArea> areas,
                                                  std::span<const land::OwnGroup> groups,
                                                  const CityNames& cities,
                                                  const wire::WorldPosition& here);
};

}  // namespace vw::client
