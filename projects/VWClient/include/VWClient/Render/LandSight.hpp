#pragma once

#include <VWClient/Render/ViewBounds.hpp>

#include <simd/simd.h>

namespace vw::client {

/// From where land is seen.
struct LandSight {
    simd_float3 eye;
    const ViewBounds& bounds;
    /// It is drawn as finely as if it were this many times as near; see GraphicsChoice.
    float nearness = 1.0F;
};

}  // namespace vw::client
