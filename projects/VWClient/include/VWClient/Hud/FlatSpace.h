#pragma once

// Shared by C++ and Metal, so both sides agree on every byte.

#include <VWClient/Render/FarDepth.h>

#include <simd/simd.h>

/// Where flat things hang: in the player's view or in their room. See FlatSpaces.
struct VWFlatSpace {
    /// One for each eye.
    simd_float4x4 clip_from_space[2];
    /// Not 0 for the view.
    unsigned int is_view;
};

#ifdef __METAL_VERSION__
inline float4 on_screen(float3 place, ushort eye, constant VWFlatSpace& space) {
    float4 position = space.clip_from_space[eye] * float4(place, 1.0);
    if (space.is_view) {
        // The system corrects each frame for how the head really moved, which nobody can
        // switch off. It shifts near things most, and what is far away only turns. What is
        // fixed in the view must stay, so it counts as far as the sky.
        position.z = VW_FAR_DEPTH * position.w;
    }
    return position;
}
#endif
