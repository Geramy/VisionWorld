#pragma once

#include <VWPhysics/Core/Real3.hpp>

#include <cstdint>

namespace vw::physics {

enum class ShapeSort : std::uint32_t { Ball, Box, Capsule, Hull, Mesh };

/// The outline of a thing around the middle of its mass. The layout is fixed, so that a
/// graphics chip can read it.
struct Shape {
    /// Ball and capsule: the radius in `radius`. Box: half of each side in `half`. Capsule:
    /// half the way between the middles of its round ends, along y, in half.y. Hull: half the
    /// size of a box around it in `half`, and how many times as large as made in `radius`.
    Real3 half;
    float radius = 0.0F;
    ShapeSort sort = ShapeSort::Ball;
    /// The furthest any point is from the middle.
    float reach = 0.0F;
    /// Which of the world's hulls it is.
    std::uint32_t hull = 0;
    float cubic_metres = 0.0F;

    /// Things are 2 cm to 20 m in size, so that they neither tunnel nor wobble.
    static constexpr float kSmallest = 0.01F;
    static constexpr float kLargest = 20.0F;
    /// What never moves may be larger: a wall, a hall.
    static constexpr float kLargestFixed = 64.0F;
    /// Of a ball of radius 1.
    static constexpr float kBallVolume = 4.18879020F;

    [[nodiscard]] static Shape ball(float radius) {
        return {{}, radius, ShapeSort::Ball, radius, 0, kBallVolume * radius * radius * radius};
    }
    [[nodiscard]] static Shape box(const Real3& half) {
        return {half, 0.0F, ShapeSort::Box, half.length(), 0, 8.0F * half.x * half.y * half.z};
    }
    [[nodiscard]] static Shape capsule(float half_length, float radius) {
        const auto volume = radius * radius * (kBallVolume * radius + 1.5F * kBallVolume * half_length);
        return {{0.0F, half_length, 0.0F}, radius, ShapeSort::Capsule, half_length + radius, 0, volume};
    }
    /// Boxes may be longer one way than another, capsules may be longer along y only, and
    /// balls and hulls keep their form.
    [[nodiscard]] Shape scaled(const Real3& scale) const {
        switch (sort) {
            case ShapeSort::Ball: return ball(radius * scale.x);
            case ShapeSort::Capsule: return capsule(half.y * scale.y, radius * scale.x);
            case ShapeSort::Hull:
                return {half * scale.x, radius * scale.x, sort, reach * scale.x, hull,
                        cubic_metres * scale.x * scale.x * scale.x};
            case ShapeSort::Mesh: {
                const Real3 scaled_half{half.x * scale.x, half.y * scale.y, half.z * scale.z};
                return {scaled_half, 1.0F, sort, scaled_half.length(), hull,
                        cubic_metres * scale.x * scale.y * scale.z};
            }
            default: return box({half.x * scale.x, half.y * scale.y, half.z * scale.z});
        }
    }
    [[nodiscard]] constexpr bool is_round() const { 
        return sort == ShapeSort::Ball || sort == ShapeSort::Capsule;
    }
};
static_assert(sizeof(Shape) == 32);

}  // namespace vw::physics
