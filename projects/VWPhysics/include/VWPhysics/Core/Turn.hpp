#pragma once

#include <VWPhysics/Core/Real3.hpp>

namespace vw::physics {

/// Which way a thing is turned: a quaternion of length 1.
struct Turn {
    float x = 0.0F;
    float y = 0.0F;
    float z = 0.0F;
    float w = 1.0F;

    /// The shortest way from one direction to another, which must not be its opposite.
    [[nodiscard]] static Turn between(const Real3& from, const Real3& to) {
        const auto axis = from.cross(to);
        return Turn{axis.x, axis.y, axis.z, 1.0F + from.dot(to)}.normalized();
    }
    /// From the thing's +y to `up`. Where its sides point to depends on the place.
    [[nodiscard]] static Turn upright(const Real3& up) {
        constexpr float kAlmostDown = -0.999999F;
        return up.y < kAlmostDown ? Turn{1.0F, 0.0F, 0.0F, 0.0F} : between({0.0F, 1.0F, 0.0F}, up);
    }
    /// Upright and with its +x to `side`, which is level.
    [[nodiscard]] static Turn upright(const Real3& up, const Real3& side) {
        const auto standing = upright(up);
        const auto now = standing.apply({1.0F, 0.0F, 0.0F});
        constexpr float kAlmostBehind = -0.999F;
        const bool is_behind = now.dot(side) < kAlmostBehind;
        const auto around = is_behind ? Turn{up.x, up.y, up.z, 0.0F} : between(now, side);
        return (around * standing).normalized();
    }
    [[nodiscard]] friend constexpr bool operator==(const Turn&, const Turn&) = default;
    /// First `b`, then `a`.
    [[nodiscard]] friend constexpr Turn operator*(const Turn& a, const Turn& b) {
        return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
                a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
                a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
                a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
    }
    [[nodiscard]] constexpr Turn back() const { return {-x, -y, -z, w}; }
    [[nodiscard]] Turn normalized() const {
        const auto shrink = 1.0F / std::sqrt(x * x + y * y + z * z + w * w);
        return {x * shrink, y * shrink, z * shrink, w * shrink};
    }

    [[nodiscard]] constexpr Real3 apply(const Real3& v) const {
        const Real3 axis{x, y, z};
        const auto twice = axis.cross(v) * 2.0F;
        return v + twice * w + axis.cross(twice);
    }
    /// Turned on by `angle`, an axis in the axes of the planet times radians. For small ones.
    [[nodiscard]] Turn turned_by(const Real3& angle) const {
        const Turn half{angle.x * 0.5F, angle.y * 0.5F, angle.z * 0.5F, 0.0F};
        const auto change = half * *this;
        return Turn{x + change.x, y + change.y, z + change.z, w + change.w}.normalized();
    }
};

}  // namespace vw::physics
