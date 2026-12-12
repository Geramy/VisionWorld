#pragma once

#include <VWShared/Avatar/Vector3.hpp>

namespace vw::avatar {

/// A unit quaternion. The default turns nothing.
struct Rotation {
    float x = 0.0F;
    float y = 0.0F;
    float z = 0.0F;
    float w = 1.0F;

    friend constexpr bool operator==(const Rotation&, const Rotation&) = default;

    /// `second * first` turns by `first`, then by `second`.
    friend constexpr Rotation operator*(const Rotation& a, const Rotation& b) {
        return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
                a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
                a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
                a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
    }

    [[nodiscard]] constexpr Rotation inverse() const { return {-x, -y, -z, w}; }

    [[nodiscard]] constexpr Vector3 turn(const Vector3& v) const {
        const auto turned = *this * Rotation{v.x, v.y, v.z, 0.0F} * inverse();
        return {turned.x, turned.y, turned.z};
    }
};

}  // namespace vw::avatar
