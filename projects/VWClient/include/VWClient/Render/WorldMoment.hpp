#pragma once

#include <VWClient/Land/WorldGround.hpp>
#include <VWClient/Menu/HoldRing.hpp>
#include <VWClient/Render/ShaderTypes.h>
#include <VWClientCore/Movement/RoomPlacement.hpp>
#include <VWClientCore/World/AvatarPose.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <span>

namespace vw::client {

/// Everything in the world that differs from one frame to the next.
struct WorldMoment {
    /// Where the player's real room stands.
    RoomPlacement room;
    /// How fast the room moves, which the player's body does not feel.
    float metres_per_second;
    std::span<const AvatarPose> others;
    const WorldGround& ground;
    VWClouds clouds;
    /// Where the point is that all places are measured from.
    wire::WorldPosition origin;
    HoldRing hold{};
};

}  // namespace vw::client
