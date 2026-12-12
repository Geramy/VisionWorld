#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Land/CityPlace.hpp>
#include <VWShared/Land/TileSet.hpp>

#include <optional>

namespace vw::land {

/// Land of a player, or of a group they are in, as they are told about it.
struct OwnArea {
    [[nodiscard]] bool operator==(const OwnArea&) const = default;
    [[nodiscard]] bool is_whole_city() const { return tiles == TileSet::whole_city(); }

    AreaId area{};
    AreaId city{};
    CityPlace place;
    /// Empty when it is the player's own.
    std::optional<GroupId> group;
    TileSet tiles;
};

}  // namespace vw::land
