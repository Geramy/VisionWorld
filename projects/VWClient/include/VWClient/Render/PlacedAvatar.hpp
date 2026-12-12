#pragma once

#include <VWClient/Render/ShaderTypes.h>
#include <VWShared/Core/Ids.hpp>

#include <string>

namespace vw::client {

/// Someone where they are drawn.
struct PlacedAvatar {
    VWAvatar avatar;
    /// From the eye, for a life-size avatar.
    float metres;
    std::string name;
    PlayerId player{};
    /// By this player, so they are only an outline.
    bool is_blocked = false;
};

}  // namespace vw::client
