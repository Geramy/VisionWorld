#pragma once

#include <VWClient/Render/WorldMoment.hpp>

#include <simd/simd.h>

namespace vw::client {

/// What the map needs to know in one frame.
struct MapMoment {
    const WorldMoment& world;
    simd_float4x4 world_from_room;
    simd_float4x4 room_from_head;
    /// As in VWSceneUniforms.
    simd_float2 ground_offset;
};

}  // namespace vw::client
