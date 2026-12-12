#pragma once

namespace vw::avatar {

/// Metres or a direction, in the axes of the skeleton: x to the person's left, y up,
/// z forward. The world's avatars look along -z, so they are turned by half a circle
/// when they are placed.
struct Vector3 {
    float x = 0.0F;
    float y = 0.0F;
    float z = 0.0F;

    friend constexpr bool operator==(const Vector3&, const Vector3&) = default;

    friend constexpr Vector3 operator+(const Vector3& a, const Vector3& b) {
        return {a.x + b.x, a.y + b.y, a.z + b.z};
    }
    friend constexpr Vector3 operator-(const Vector3& a, const Vector3& b) {
        return {a.x - b.x, a.y - b.y, a.z - b.z};
    }
    friend constexpr Vector3 operator*(const Vector3& a, float factor) {
        return {a.x * factor, a.y * factor, a.z * factor};
    }
};

}  // namespace vw::avatar
