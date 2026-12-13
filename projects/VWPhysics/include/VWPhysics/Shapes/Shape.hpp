#pragma once

#include <VWPhysics/Core/Real3.hpp>

#include <cstdint>

namespace vw::physics {

enum class ShapeSort : std::uint32_t { Ball, Box, Capsule };

/// The outline of a thing around the middle of its mass. The layout is fixed, so that a
/// graphics chip can read it.
struct Shape {
    /// Ball and capsule: the radius in `radius`. Box: half of each side in `half`. Capsule:
    /// half the way between the middles of its round ends, along y, in half.y.
    Real3 half;
    float radius = 0.0F;
    ShapeSort sort = ShapeSort::Ball;
    /// The furthest any point is from the middle.
    float reach = 0.0F;
    std::uint32_t unused[2] = {};

    /// Things are 2 cm to 20 m in size, so that they neither tunnel nor wobble.
    static constexpr float kSmallest = 0.01F;
    static constexpr float kLargest = 20.0F;

    [[nodiscard]] static Shape ball(float radius) {
        return {{}, radius, ShapeSort::Ball, radius, {}};
    }
    [[nodiscard]] static Shape box(const Real3& half) {
        return {half, 0.0F, ShapeSort::Box, half.length(), {}};
    }
    [[nodiscard]] static Shape capsule(float half_length, float radius) {
        return {{0.0F, half_length, 0.0F}, radius, ShapeSort::Capsule, half_length + radius, {}};
    }
    /// Boxes may be longer one way than another, capsules may be longer along y only.
    [[nodiscard]] Shape scaled(const Real3& scale) const {
        switch (sort) {
            case ShapeSort::Ball: return ball(radius * scale.x);
            case ShapeSort::Capsule: return capsule(half.y * scale.y, radius * scale.x);
            default: return box({half.x * scale.x, half.y * scale.y, half.z * scale.z});
        }
    }
    [[nodiscard]] constexpr bool is_round() const { return sort != ShapeSort::Box; }
};
static_assert(sizeof(Shape) == 32);

}  // namespace vw::physics
