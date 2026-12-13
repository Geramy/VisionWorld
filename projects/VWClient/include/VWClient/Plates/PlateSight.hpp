#pragma once

#include <VWClient/Render/ViewBounds.hpp>
#include <VWClientCore/View/PlateCover.hpp>

#include <simd/simd.h>

#include <cstddef>

namespace vw::client {

/// What the player sees this frame, for plates that hang in the world.
struct PlateSight {
    const simd_float4x4& world_from_head;
    /// Of both eyes together.
    const ViewBounds& bounds;
    /// In the world, like the plates. Plates with long texts add themselves.
    PlateCover& cover;
    /// The memory that this frame may write; see SceneUniformRing.
    std::size_t slot;

    /// The point between both eyes.
    [[nodiscard]] simd_float3 eye() const { return world_from_head.columns[3].xyz; }
};

}  // namespace vw::client
