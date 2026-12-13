#pragma once

#include <VWPhysics/Core/Real3.hpp>

#include <cstddef>
#include <limits>
#include <span>

namespace vw::physics {

/// Something that a person may not walk through.
struct Barrier {
    /// Towards the person, length 1.
    Real3 normal;
    /// Metres until they meet it.
    float room = 0.0F;
    /// It gives way when more than so many metres would be needed. Walls never do; with a
    /// small number people could push each other softly.
    float most_push = std::numeric_limits<float>::max();
    /// How far it has pushed. Only for Slide.
    float push = 0.0F;
};

/// What is left of a step between barriers.
struct Slide {
    /// The step nearest to `wanted` that passes none of them, after Catto, Solver2D and the
    /// character mover of Box2D (2025). Nothing at all when they leave no way.
    [[nodiscard]] static Real3 along(const Real3& wanted, std::span<Barrier> barriers);
};

}  // namespace vw::physics
