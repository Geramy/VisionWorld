#pragma once

#include <VWPhysics/Core/Real3.hpp>

#include <cstddef>
#include <cstdint>

namespace vw::physics {

/// One point where two things touch or are about to.
struct TouchPoint {
    /// From the middle of `a`.
    Real3 arm;
    /// Metres between the two, below 0 where they overlap.
    float gap = 0.0F;
    /// Newton seconds that kept them apart in the last small step.
    float pressed = 0.0F;
    /// Which corner or side it is, to know it again in the next step.
    std::uint32_t mark = 0;
    /// The most that pressed during the step, and how fast the two met before it.
    float strongest = 0.0F;
    float apart = 0.0F;
};

/// How two things, a and b, touch: up to four points with one direction. Its layout is
/// fixed, so that a graphics chip can read it.
struct Manifold {
    static constexpr std::size_t kMostPoints = 4;

    /// From a to b, length 1.
    Real3 normal;
    std::uint32_t count = 0;
    /// The way from the middle of a to the middle of b.
    Real3 offset;
    float friction = 0.0F;
    /// Newton seconds along the surface in the last small step, and Newton metre seconds
    /// about the normal.
    Real3 dragged;
    float twisted = 0.0F;
    float bounce = 0.0F;
    /// Metres: what rolling costs, times the radius of what rolls.
    float rolling = 0.0F;
    float unused[2] = {};
    TouchPoint points[kMostPoints];

    /// Takes over what the same points held in the step before.
    void remember(const Manifold& before) {
        for (std::uint32_t i = 0; i < count; ++i) {
            for (std::uint32_t j = 0; j < before.count; ++j) {
                if (points[i].mark == before.points[j].mark) {
                    points[i].pressed = before.points[j].pressed;
                    break;
                }
            }
        }
        if (before.count > 0) {
            dragged = before.dragged;
            twisted = before.twisted;
        }
    }
};
static_assert(sizeof(TouchPoint) == 32 && sizeof(Manifold) == 192);

}  // namespace vw::physics
