#pragma once

#include <VWSchemas/common/Space_generated.h>
#include <VWShared/Avatar/AvatarLook.hpp>
#include <VWShared/Core/Ids.hpp>

#include <memory>
#include <string>

namespace vw::client {

/// How to draw one player in one frame.
struct AvatarPose {
    PlayerId player{};
    /// Metres from the origin of the snapshot.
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
};

}  // namespace vw::client
