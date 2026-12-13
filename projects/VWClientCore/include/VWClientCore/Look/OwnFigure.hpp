#pragma once

#include <VWClientCore/Look/DressingRoom.hpp>
#include <VWClientCore/World/AvatarPose.hpp>
#include <VWShared/Avatar/TrackedBody.hpp>

namespace vw::client {

/// The player's own body, which they see when they look down. Nobody sees their own head.
struct OwnFigure {
    /// The feet are on the floor of the player's room, which need not be on the ground.
    AvatarPose pose;
    /// Null for someone who has not chosen.
    DressingRoom::Look look;
    /// From that floor.
    avatar::TrackedBody body;
};

}  // namespace vw::client
