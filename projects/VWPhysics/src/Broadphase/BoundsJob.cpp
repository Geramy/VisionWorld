#include <VWPhysics/Broadphase/BoundsJob.hpp>
#include <VWPhysics/Ground/GroundTouch.hpp>

#include <cmath>

namespace vw::physics {
namespace {

/// How far it goes from its middle along each axis of the planet.
[[nodiscard]] Real3 extents(const Shape& shape, const Turn& turn) {
    const auto size = [](const Real3& v) {
        return Real3{std::fabs(v.x), std::fabs(v.y), std::fabs(v.z)};
    };
    const auto y = size(turn.apply({0.0F, shape.half.y, 0.0F}));
    if (shape.is_round()) {
        return y + Real3{shape.radius, shape.radius, shape.radius};
    }
    return y + size(turn.apply({shape.half.x, 0.0F, 0.0F})) +
           size(turn.apply({0.0F, 0.0F, shape.half.z}));
}

[[nodiscard]] Real3 positive(const Real3& v) {
    return {v.x > 0.0F ? v.x : 0.0F, v.y > 0.0F ? v.y : 0.0F, v.z > 0.0F ? v.z : 0.0F};
}

constexpr Real3 kRoom{GroundTouch::kMargin, GroundTouch::kMargin, GroundTouch::kMargin};

}  // namespace

Bounds BoundsJob::tight(const Shape& shape, const Stand& stand) {
    const auto around = extents(shape, stand.turn) + kRoom;
    return Bounds::around(stand.place, around, around);
}

void BoundsJob::work(const Share& share) const {
    /// A thing may move so far before the tree has to know.
    constexpr float kSlack = 0.1F;
    constexpr float kStepsAhead = 4.0F;
    for (auto i = share.first; i < share.last; ++i) {
        const auto slot = slots[i];
        auto& body = bodies[slot];
        const auto& stand = stands[slot];
        const auto& flight = flights[slot];
        const auto travel =
            body.is_waiting ? Real3{} : (flight.speed + gains[slot].speed * seconds) * seconds;
        const auto turns = flight.spin.length() * seconds;
        const auto swing = body.shape.reach * (turns < 1.0F ? turns : 1.0F);
        const auto around = extents(body.shape, stand.turn) + kRoom + Real3{swing, swing, swing};
        const auto needed =
            Bounds::around(stand.place, around + positive(-travel), around + positive(travel));
        if (!body.is_mover && tree.bounds_of(body.leaf).holds(needed)) {
            continue;
        }
        body.is_mover = true;
        const auto more = around + Real3{kSlack, kSlack, kSlack};
        boxes[i] = Bounds::around(stand.place, more + positive(-travel) * kStepsAhead,
                                  more + positive(travel) * kStepsAhead);
    }
}

}  // namespace vw::physics
