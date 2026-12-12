#pragma once

#include <VWClientCore/Options/Ability.hpp>
#include <VWSchemas/common/Space_generated.h>
#include <VWShared/Core/Ids.hpp>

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
    /// For maps only, and whether the player has marked that place.
    bool is_on_large_map = false;
    bool is_marked = false;
};

}  // namespace vw::client
