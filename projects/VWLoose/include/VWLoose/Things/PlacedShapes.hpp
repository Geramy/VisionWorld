#pragma once

#include <VWPhysics/World/Thing.hpp>
#include <VWPhysics/World/WorldState.hpp>
#include <VWShared/Things/ThingForm.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <utility>
#include <vector>

namespace vw::loose {

/// What people built, as the physics has it: things that never move.
class PlacedShapes {
public:
    static constexpr physics::KindId kBuilt{1001};

    struct Solid {
        /// The thing when its own middle stands at `place`.
        [[nodiscard]] physics::Thing at(const physics::BodyCard& card, const globe::Place& place,
                                        const physics::Turn& turn) const;

        physics::BodyKind kind;
        /// Where the middle of its mass is, and how that is turned.
        physics::Real3 middle{};
        physics::Turn turn{};
    };

    /// The material and the two shapes that only need a size.
    static void add_to(physics::Catalogue& catalogue);

    /// What `form` is in `world`. Cones, cylinders and ramps need a hull of their own for
    /// each size, which is made when it is first asked for. Empty when the world does not
    /// take it.
    [[nodiscard]] std::optional<Solid> solid(physics::WorldState& world,
                                             const things::ThingForm& form);
    /// Same shape as a free-moving dynamic body with mass and surface from `form`.
    [[nodiscard]] std::optional<Solid> dynamic(physics::WorldState& world,
                                               const things::ThingForm& form);

    /// How many hulls were made. The world keeps each.
    [[nodiscard]] std::size_t hulls() const { return hulls_.size(); }

private:
    /// Width, height and depth, in millimetres.
    using Size = std::pair<things::Shape, std::array<std::int32_t, 3>>;

    /// The corners of a shape that has a hull.
    [[nodiscard]] static std::vector<physics::Real3> corners(const things::ThingForm& form,
                                                             const physics::Real3& half);

    std::map<Size, physics::ShapeId> hulls_;
};

}  // namespace vw::loose
