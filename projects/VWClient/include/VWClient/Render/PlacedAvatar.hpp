#pragma once

#include <VWClient/Render/PersonBody.hpp>
#include <VWClient/Render/PersonSkin.hpp>
#include <VWClient/Render/ShaderTypes.h>
#include <VWShared/Avatar/AvatarLook.hpp>
#include <VWShared/Avatar/TrackedBody.hpp>
#include <VWShared/Core/Ids.hpp>

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace vw::client {

/// Someone where they are drawn.
struct PlacedAvatar {
    VWAvatar avatar;
    /// From the eye, for a life-size avatar.
    float metres;
    /// The highest point of the hair, or of the simple figure.
    simd_float3 top{};
    std::string name;
    PlayerId player{};
    /// By this player, so they are only an outline.
    bool is_blocked = false;
    /// Null for someone who has not chosen.
    std::shared_ptr<const avatar::AvatarLook> look{};
    /// For someone who changed the body of their look, and null for all others.
    std::shared_ptr<const PersonBody> body{};
    /// Where the things of that body hang, for an animation that moves them. Those that are not
    /// listed hang where they belong.
    std::vector<Hanging> hangings{};
    /// For someone with a painted skin, and null for all others.
    std::shared_ptr<const PersonSkin> skin{};
    /// See AvatarPose.
    float voice_level = 0.0F;
    /// For someone who is turned like a thing and does not step: see ShownFigure.
    std::optional<float> turned{};
    /// How they really hold themselves, for someone whose headset says so.
    std::optional<avatar::TrackedBody> tracked{};
    /// The player themselves, whose head is not drawn.
    bool is_own = false;
};

}  // namespace vw::client
