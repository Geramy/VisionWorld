#pragma once

#include <VWClientCore/Options/Ability.hpp>
#include <VWClientCore/Ownership/LandNews.hpp>
#include <VWClientCore/Waypoints/Waypoint.hpp>
#include <VWSchemas/common/Space_generated.h>
#include <VWShared/Core/CompanionRole.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Things/Thing.hpp>

#include <optional>
#include <string>
#include <vector>

namespace vw::client {

/// What the player looked at when they pinched and held. Without abilities it is
/// nothing, such as the sky.
struct Target {
    std::vector<Ability> abilities{};
    /// Where it is, in the world and in metres from the player.
    wire::WorldPosition place{};
    float metres_away = 0.0F;
    /// False on a cliff and in deep water, where that is known.
    bool can_stand = true;
    /// For people only.
    PlayerId player{};
    std::string name{};
    CompanionRole companion = CompanionRole::None;
    /// For maps only.
    bool is_on_large_map = false;
    /// For maps and waypoints: whether the player has marked that place.
    bool is_marked = false;
    Waypoint::Id waypoint{};
    /// For things only.
    ThingId thing{};
    bool is_own_thing = false;
    PersonId owner{};
    /// Empty when the server has not said it.
    std::string owner_name{};
    /// Whether it has a material and a colour of its own.
    bool has_material = true;
    /// Whether the thing is solid, physical or walk-through.
    things::Hold thing_hold = things::Hold::Fixed;
    /// Whether players may physically grab or manipulate the thing.
    bool is_interactable = false;
    /// 1-based named mesh part / vertex group hit by the ray (0 = whole object).
    std::uint32_t part_id = 0;
    std::string part_name{};
    /// For all but people, once the server has told about the land there.
    std::optional<LandNews> land{};
};

}  // namespace vw::client
