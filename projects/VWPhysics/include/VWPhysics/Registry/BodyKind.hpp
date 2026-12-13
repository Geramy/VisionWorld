#pragma once

#include <VWPhysics/Core/Handles.hpp>
#include <VWPhysics/Core/Real3.hpp>

#include <cstdint>

namespace vw::physics {

/// How something takes part.
enum class Motion : std::uint8_t {
    /// Never moves: a wall, a road.
    Fixed,
    /// Goes where the game says and pushes what is in its way: a hand, a lift.
    Led,
    /// Falls, rolls and can be pushed.
    Free,
};

/// A sort of thing, described from registered pieces. Scripts and players make new ones
/// out of these, never code of their own.
struct BodyKind {
    ShapeId shape{};
    MaterialId material{};
    Motion motion = Motion::Free;
    /// Larger or smaller than registered. Balls and hulls take the same for all three, capsules for x
    /// and z.
    Real3 scale{1.0F, 1.0F, 1.0F};
    /// Kilograms. 0 works it out from the shape and the density.
    float kilograms = 0.0F;
};

}  // namespace vw::physics
