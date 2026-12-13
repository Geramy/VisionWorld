#pragma once

#include <VWPhysics/Contacts/Manifold.hpp>
#include <VWPhysics/Registry/Material.hpp>
#include <VWPhysics/Shapes/Shape.hpp>

#include <cmath>

namespace vw::physics {

/// What two materials make of a touch.
struct Surface {
    float friction = 0.0F;
    float bounce = 0.0F;
    float rolling = 0.0F;

    [[nodiscard]] static Surface between(const Material& a, const Material& b) {
        return {std::sqrt(a.friction * b.friction), a.bounce > b.bounce ? a.bounce : b.bounce,
                a.rolling > b.rolling ? a.rolling : b.rolling};
    }

    /// What has corners does not roll.
    void write_to(Manifold& manifold, float radius) const {
        manifold.friction = friction;
        manifold.bounce = bounce;
        manifold.rolling = rolling * radius;
    }
};

}  // namespace vw::physics
