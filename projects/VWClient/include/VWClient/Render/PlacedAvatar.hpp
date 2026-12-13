#pragma once

#include <VWClient/Render/ShaderTypes.h>
#include <VWShared/Avatar/AvatarLook.hpp>
#include <VWShared/Core/Ids.hpp>

#include <memory>
#include <optional>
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
    /// Null for someone who has not chosen.
    std::shared_ptr<const avatar::AvatarLook> look{};
    /// For someone who is turned like a thing and does not step: see ShownFigure.
    std::optional<float> turned{};
};

}  // namespace vw::client
