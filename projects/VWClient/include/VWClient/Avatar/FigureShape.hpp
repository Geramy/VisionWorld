#pragma once

#include <simd/simd.h>

namespace vw::client {

/// The soft, rounded body of a person, described by how far any point is from it.
/// Feet at the origin, facing -z, measured in metres.
class FigureShape {
public:
    /// A box with room around the whole figure.
    static constexpr simd_float3 kLowest{-0.50F, -0.06F, -0.30F};
    static constexpr simd_float3 kHighest{0.50F, 1.84F, 0.30F};

    /// Negative inside.
    [[nodiscard]] static float distance_to(simd_float3 point);

    /// How much a point moves with the leg or arm on its side, from 0 to 1.
    [[nodiscard]] static float leg_at(simd_float3 point);
    [[nodiscard]] static float arm_at(simd_float3 point);
};

}  // namespace vw::client
