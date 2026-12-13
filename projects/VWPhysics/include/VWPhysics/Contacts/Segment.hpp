#pragma once

#include <VWPhysics/Core/Real3.hpp>

namespace vw::physics {

/// The middle line of a ball or a capsule. A ball's has no length.
struct Segment {
    Real3 from;
    Real3 to;

    [[nodiscard]] constexpr Real3 at(float part) const { return from + (to - from) * part; }
};

[[nodiscard]] constexpr float between(float value, float lowest, float highest) {
    return value < lowest ? lowest : (value > highest ? highest : value);
}

/// Where two segments are nearest, as parts of their lengths.
struct NearestParts {
    float a = 0.0F;
    float b = 0.0F;
};

/// After Ericson, Real-Time Collision Detection, 5.1.9.
[[nodiscard]] constexpr NearestParts nearest_parts(const Segment& a, const Segment& b) {
    constexpr float kPoint = 1.0e-10F;
    const auto way_a = a.to - a.from;
    const auto way_b = b.to - b.from;
    const auto apart = a.from - b.from;
    const auto long_a = way_a.dot(way_a);
    const auto long_b = way_b.dot(way_b);
    const auto f = way_b.dot(apart);
    if (long_a <= kPoint) {
        return {0.0F, long_b <= kPoint ? 0.0F : between(f / long_b, 0.0F, 1.0F)};
    }
    const auto c = way_a.dot(apart);
    if (long_b <= kPoint) {
        return {between(-c / long_a, 0.0F, 1.0F), 0.0F};
    }
    const auto both = way_a.dot(way_b);
    const auto spread = long_a * long_b - both * both;
    auto on_a = spread > 1.0e-6F * long_a * long_b
                    ? between((both * f - c * long_b) / spread, 0.0F, 1.0F)
                    : 0.5F;
    const auto on_b = between((both * on_a + f) / long_b, 0.0F, 1.0F);
    on_a = between((both * on_b - c) / long_a, 0.0F, 1.0F);
    return {on_a, on_b};
}

}  // namespace vw::physics
