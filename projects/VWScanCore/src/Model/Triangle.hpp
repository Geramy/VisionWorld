#pragma once

#include <VWShared/Avatar/Vector3.hpp>

#include <cmath>
#include <optional>

namespace vw::scan {

struct Triangle {
    avatar::Vector3 a;
    avatar::Vector3 b;
    avatar::Vector3 c;

    /// Out of the side on which the corners go against the clock, and twice as long as the area.
    [[nodiscard]] avatar::Vector3 outward() const {
        const auto u = b - a;
        const auto v = c - a;
        return {u.y * v.z - u.z * v.y, u.z * v.x - u.x * v.z, u.x * v.y - u.y * v.x};
    }

    [[nodiscard]] static float dot(const avatar::Vector3& a, const avatar::Vector3& b) {
        return a.x * b.x + a.y * b.y + a.z * b.z;
    }

    /// Nothing for one without a length.
    [[nodiscard]] static std::optional<avatar::Vector3> direction(const avatar::Vector3& v) {
        const auto length = std::hypot(v.x, v.y, v.z);
        return length > 0.0F && std::isfinite(length) ? std::optional{v * (1.0F / length)} : std::nullopt;
    }
};

}  // namespace vw::scan
