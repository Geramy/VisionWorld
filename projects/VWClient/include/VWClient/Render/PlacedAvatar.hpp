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
};

}  // namespace vw::client
