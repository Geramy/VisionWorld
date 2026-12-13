#pragma once

#include <VWShared/Globe/Vector.hpp>

#include <cmath>

namespace vw::physics {

/// Three small numbers: a way, a speed or a direction in the axes of the planet. A place is
/// never kept in one, only the way from something near.
struct Real3 {
    float x = 0.0F;
    float y = 0.0F;
    float z = 0.0F;

    [[nodiscard]] static constexpr Real3 from(const globe::Vector& v) {
        return {static_cast<float>(v.x), static_cast<float>(v.y), static_cast<float>(v.z)};
    }
    [[nodiscard]] constexpr globe::Vector wide() const { return {x, y, z}; }

    [[nodiscard]] friend constexpr bool operator==(const Real3&, const Real3&) = default;
    [[nodiscard]] friend constexpr Real3 operator+(const Real3& a, const Real3& b) {
        return {a.x + b.x, a.y + b.y, a.z + b.z};
    }
    [[nodiscard]] friend constexpr Real3 operator-(const Real3& a, const Real3& b) {
        return {a.x - b.x, a.y - b.y, a.z - b.z};
    }
    [[nodiscard]] friend constexpr Real3 operator-(const Real3& a) { return {-a.x, -a.y, -a.z}; }
    [[nodiscard]] friend constexpr Real3 operator*(const Real3& a, float factor) {
        return {a.x * factor, a.y * factor, a.z * factor};
    }
    constexpr Real3& operator+=(const Real3& other) { return *this = *this + other; }
    constexpr Real3& operator-=(const Real3& other) { return *this = *this - other; }

    /// The same with 0 in place of -0. Whether a sum of nothing ends as 0 or -0 can depend on
    /// what was worked out beside it, and results have to be the same to the last bit.
    [[nodiscard]] constexpr Real3 without_minus_zero() const {
        return {x + 0.0F, y + 0.0F, z + 0.0F};
    }

    [[nodiscard]] constexpr float dot(const Real3& other) const {
        return x * other.x + y * other.y + z * other.z;
    }
    [[nodiscard]] constexpr Real3 cross(const Real3& other) const {
        return {y * other.z - z * other.y, z * other.x - x * other.z, x * other.y - y * other.x};
    }
    [[nodiscard]] float length() const { return std::sqrt(dot(*this)); }
    /// Not for a vector without length.
    [[nodiscard]] Real3 normalized() const { return *this * (1.0F / length()); }
};

}  // namespace vw::physics
