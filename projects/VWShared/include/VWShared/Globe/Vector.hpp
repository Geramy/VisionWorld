#pragma once

#include <cmath>

namespace vw::globe {

/// Metres or a direction. In the axes of the planet y points to the north pole, z to where
/// longitude 0 meets the equator, and x to 90 degrees east.
struct Vector {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;

    [[nodiscard]] friend constexpr bool operator==(const Vector&, const Vector&) = default;
    [[nodiscard]] friend constexpr Vector operator+(const Vector& a, const Vector& b) {
        return {a.x + b.x, a.y + b.y, a.z + b.z};
    }
    [[nodiscard]] friend constexpr Vector operator-(const Vector& a, const Vector& b) {
        return {a.x - b.x, a.y - b.y, a.z - b.z};
    }
    [[nodiscard]] friend constexpr Vector operator*(const Vector& a, double factor) {
        return {a.x * factor, a.y * factor, a.z * factor};
    }
    [[nodiscard]] constexpr double dot(const Vector& other) const {
        return x * other.x + y * other.y + z * other.z;
    }
    [[nodiscard]] constexpr Vector cross(const Vector& other) const {
        return {y * other.z - z * other.y, z * other.x - x * other.z, x * other.y - y * other.x};
    }
    [[nodiscard]] double length() const { return std::sqrt(dot(*this)); }
    /// Not for a vector without length.
    [[nodiscard]] Vector normalized() const { return *this * (1.0 / length()); }
};

}  // namespace vw::globe
