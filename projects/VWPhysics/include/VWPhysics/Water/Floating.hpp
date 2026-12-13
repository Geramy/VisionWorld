#pragma once

#include <VWPhysics/Bodies/BodyView.hpp>
#include <VWPhysics/Registry/IForce.hpp>

namespace vw::physics {

/// The water at some place.
struct WaterHere {
    /// How far the surface is above the place. Below 0 in the air.
    float metres_over = 0.0F;
    /// Away from the centre of the planet, 1 long.
    Real3 up;
    /// Metres per second.
    Real3 stream{};
    /// Kilograms per cubic metre.
    float density = 1'000.0F;
};

/// What water does to a thing: it lifts what is under the surface, holds back what moves
/// through it, carries along what is in a stream, and turns things the way they float.
class Floating {
public:
    /// `step_seconds` is that of the world, so that strong forces never push too far.
    [[nodiscard]] static Push push(const BodyView& body, const WaterHere& water,
                                   float step_seconds);

private:
    class Parts;
    class Guess;

    [[nodiscard]] static float rising(const BodyView& body, const WaterHere& water,
                                      const Parts& parts, float seconds);
};

}  // namespace vw::physics
