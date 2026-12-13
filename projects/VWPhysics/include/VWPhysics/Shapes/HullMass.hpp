#pragma once

#include <VWPhysics/Shapes/Hull.hpp>

namespace vw::physics {

/// Works out how the mass of an evenly filled hull lies.
struct HullMass {
    /// Moves and turns `hull`, whose corners and sides are known, to the middle and the axes
    /// of its mass, and fills in everything that depends on them.
    static void settle(Hull& hull);
};

}  // namespace vw::physics
