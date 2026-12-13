#pragma once

// Shared by C++ and Metal, so both sides agree on every byte. See also ShaderTypes.h.

#include <VWClient/Render/ShaderPlaces.h>
#include <VWClient/Render/ShaderTypes.h>

#include <simd/simd.h>

/// The sign of a waypoint, or the line from it down to the place.
struct VWWaypoint {
    simd_float3 centre;
    /// From the centre to the edges.
    simd_float3 right;
    simd_float3 up;
    /// From the middle of the line to its side, and half its length, in widths of the line.
    /// For a sign, half its width and height in radii of its corners.
    simd_float2 half_size;
    /// In the same unit.
    float rim;
    float opacity;
    /// For the line to a place that nobody sees from here.
    int is_dashed;
};
