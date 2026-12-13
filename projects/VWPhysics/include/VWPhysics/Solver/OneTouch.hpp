#pragma once

#include <VWPhysics/Core/Real3.hpp>

#include <cmath>

namespace vw::physics {

/// Some direction across `normal`, the same for the same normal.
[[nodiscard]] inline Real3 across(const Real3& normal) {
    const bool is_steep = normal.x * normal.x > 0.5F;
    const auto side = is_steep ? Real3{-normal.y, normal.x, 0.0F} : Real3{0.0F, -normal.z, normal.y};
    return side.normalized();
}

/// Gravity adds to the speed until the gap is closed.
[[nodiscard]] inline float speed_when_they_meet(float apart, float gain, float gap) {
    if (gap <= 0.0F || apart >= 0.0F || gain >= 0.0F) {
        return apart;
    }
    return -std::sqrt(apart * apart - 2.0F * gain * gap);
}

[[nodiscard]] inline float inverse(float value) { return value > 0.0F ? 1.0F / value : 0.0F; }

}  // namespace vw::physics
