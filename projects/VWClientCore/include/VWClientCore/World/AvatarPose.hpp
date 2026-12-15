#pragma once

#include <VWSchemas/common/Space_generated.h>
#include <VWShared/Avatar/AvatarLook.hpp>
#include <VWShared/Avatar/TrackedBody.hpp>
#include <VWShared/Core/CompanionRole.hpp>
#include <VWShared/Core/Ids.hpp>

#include <memory>
#include <optional>
#include <string>

namespace vw::client {

/// How to draw one player in one frame.
struct AvatarPose {
    PlayerId player{};
    /// Metres from the origin of the scene.
    wire::Vec3 offset{};
    float yaw = 0.0F;
    float scale = 1.0F;
    /// For a life-size avatar; a giant's legs move as slowly as they look.
    float metres_per_second = 0.0F;
    /// How far through two steps they are, in radians.
    float stride = 0.0F;
    /// Empty while nobody has said what they are called, and for someone blocked.
    std::string name{};
    /// Null for someone who has not chosen, and for someone blocked.
    std::shared_ptr<const avatar::AvatarLook> look{};
    /// By this player.
    bool is_blocked = false;
    /// How they really hold themselves, for someone who shows it. Then `offset` and `yaw` are
    /// those of their body and not of their head.
    std::optional<avatar::TrackedBody> tracked{};
    /// From 0 to 1, how much their voice moves the sign at their name.
    float voice_level = 0.0F;
    CompanionRole companion = CompanionRole::None;
    unsigned int lemon_expression = 0;
};

}  // namespace vw::client
