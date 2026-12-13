#pragma once

#include <VWPhysics/Bodies/Body.hpp>
#include <VWPhysics/Queries/ShapeRay.hpp>
#include <VWPhysics/Walking/PersonSize.hpp>
#include <VWPhysics/Walking/Slide.hpp>
#include <VWPhysics/World/WorldState.hpp>

#include <optional>
#include <vector>

namespace vw::physics {

/// Answers for somebody who walks: how far may this step go, and what do I stand on. It
/// moves nothing and pushes nobody, so it never decides about the view. The land itself is
/// not its business, only what stands on it.
class Mover {
public:
    /// What somebody can stand on: up to 40 degrees, the same as on land.
    static constexpr float kFlatEnough = 0.766F;

    /// `up` is at the person, length 1.
    Mover(const WorldState& world, const PersonSize& size, const globe::Vector& up);

    /// What a level `step` becomes between the things near `feet`. Whoever is inside
    /// something already can always leave and is never pushed out.
    [[nodiscard]] Real3 allowed(const globe::Place& feet, const Real3& step);

    /// How far above the feet the highest surface is that holds somebody here, between a step
    /// up and `down` metres below. Empty when there is none.
    [[nodiscard]] std::optional<float> floor_at(const globe::Place& feet, float down) const;

    /// How far somebody can go up before their head meets something, up to `metres`.
    [[nodiscard]] float room_above(const globe::Place& feet, float metres) const;

    /// Light things do not stop anybody: they are kicked.
    static constexpr float kHeavyEnoughKilograms = 150.0F;
    [[nodiscard]] static bool holds_people(const Body& body) {
        return !body.is_free() || body.kilograms >= kHeavyEnoughKilograms;
    }

private:
    void look_around(const globe::Place& feet, float step_metres);
    /// The nearest surface along `way`, as a part of it.
    [[nodiscard]] std::optional<RayHit> meet(const globe::Place& from, const Real3& way) const;

    const WorldState& world_;
    PersonSize size_;
    Real3 up_;
    Turn upright_;
    /// The person without the part below a step.
    Shape body_;
    float middle_height_;
    std::vector<Barrier> barriers_;
};

}  // namespace vw::physics
