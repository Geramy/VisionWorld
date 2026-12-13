#pragma once

#include <VWPhysics/Core/Real3.hpp>
#include <VWPhysics/Core/Turn.hpp>

namespace vw::physics {

/// How easily a thing is turned about each axis: the inverse of its inertia, in the axes of
/// the planet. Both halves are the same, so six numbers are enough.
struct Symmetric3 {
    float xx = 0.0F;
    float yy = 0.0F;
    float zz = 0.0F;
    float xy = 0.0F;
    float xz = 0.0F;
    float yz = 0.0F;

    /// `own` is for the axes of the thing itself.
    [[nodiscard]] static constexpr Symmetric3 turned(const Real3& own, const Turn& turn) {
        const auto x = turn.apply({1.0F, 0.0F, 0.0F});
        const auto y = turn.apply({0.0F, 1.0F, 0.0F});
        const auto z = turn.apply({0.0F, 0.0F, 1.0F});
        return {x.x * x.x * own.x + y.x * y.x * own.y + z.x * z.x * own.z,
                x.y * x.y * own.x + y.y * y.y * own.y + z.y * z.y * own.z,
                x.z * x.z * own.x + y.z * y.z * own.y + z.z * z.z * own.z,
                x.x * x.y * own.x + y.x * y.y * own.y + z.x * z.y * own.z,
                x.x * x.z * own.x + y.x * y.z * own.y + z.x * z.z * own.z,
                x.y * x.z * own.x + y.y * y.z * own.y + z.y * z.z * own.z};
    }

    [[nodiscard]] constexpr Real3 apply(const Real3& v) const {
        return {xx * v.x + xy * v.y + xz * v.z, xy * v.x + yy * v.y + yz * v.z,
                xz * v.x + yz * v.y + zz * v.z};
    }
};

}  // namespace vw::physics
