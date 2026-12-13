#pragma once

#include <VWPhysics/Bodies/BodyView.hpp>
#include <VWPhysics/Cars/CarMake.hpp>
#include <VWPhysics/Registry/IForce.hpp>

#include <array>
#include <optional>

namespace vw::physics {

/// What is straight below a wheel.
struct Road {
    /// From the wheel's middle, when its spring is pushed in, along the spring.
    float metres = 0.0F;
    Real3 normal;
    /// Of what is there, as on a ship.
    Real3 speed{};
    /// 1 on a dry road, less on grass and far less on ice.
    float grip = 1.0F;
};

/// What the springs, the tyres, the engine and the air do to a car.
class Driving {
public:
    using Roads = std::array<std::optional<Road>, CarMake::kMostWheels>;

    Driving(const BodyView& body, const CarMake& make, const CarWishes& wishes, const Real3& up,
            float step_seconds);

    [[nodiscard]] Push push(const Roads& roads) const;

private:
    /// One wheel that touches the road.
    struct Contact {
        const Wheel* wheel = nullptr;
        const Road* road = nullptr;
        /// From the middle of the car's mass to where it touches.
        Real3 at{};
        /// Along the road.
        Real3 speed{};
        float load = 0.0F;
    };

    [[nodiscard]] Contact contact_of(const Wheel& wheel, const Road& road, float share) const;
    /// What the tyre does along the road.
    [[nodiscard]] Real3 tyre(const Contact& contact, float share) const;
    /// What the engine and the brakes ask of one wheel that rolls `along` metres per second and
    /// would need `to_stop` newtons to stand still after this step.
    [[nodiscard]] float engine(const Wheel& wheel, float along) const;
    [[nodiscard]] float brakes(float along, float to_stop) const;

    const BodyView& body_;
    const CarMake& make_;
    CarWishes wishes_;
    Real3 up_;
    Real3 ahead_;
    Real3 right_;
    float seconds_;
    float turned_ = 0.0F;
    float driving_wheels_ = 1.0F;
};

}  // namespace vw::physics
