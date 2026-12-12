#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Land/CityPlace.hpp>

#include <optional>
#include <string>

namespace vw::land {

/// Whether a friend is here, and what they let the player know about where.
struct FriendPresence {
    [[nodiscard]] bool operator==(const FriendPresence&) const = default;

    bool is_online = false;
    std::optional<CityPlace> city;
    /// Empty for a city that nobody owns.
    std::string city_name;
    /// Whom to travel to. Empty when the player may not come.
    std::optional<PlayerId> player;
};

}  // namespace vw::land
