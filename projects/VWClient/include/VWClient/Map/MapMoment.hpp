#pragma once

#include <VWClientCore/World/AvatarPose.hpp>

#include <simd/simd.h>

#include <span>

namespace vw::client {

/// What the map needs to know in one frame.
struct MapMoment {
    std::span<const AvatarPose> others;
    /// These two are as in VWSceneUniforms.
    float sea_level;
    simd_float2 ground_offset;
    simd_float4x4 world_from_room;
    simd_float4x4 room_from_head;
    /// When the player sees the frame, in seconds.
    double shown_at;
};

}  // namespace vw::client
