#pragma once

#include <VWClient/Land/WorldGround.hpp>
#include <VWClient/Map/LargeMapMoment.hpp>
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
    /// See EdgeFade.
    float edges_darkened;
    std::span<const AvatarPose> others;
    const WorldGround& ground;
    VWClouds clouds;
    /// Where the point is that all places are measured from.
    wire::WorldPosition origin;
    /// 1 when the player must see nothing.
    float darkness;
    LargeMapMoment large_map;
    HoldRing hold{};
    /// From 0 to 1, while a pinch is on the menu's button.
    float menu_button_pressed = 0.0F;
};

}  // namespace vw::client
