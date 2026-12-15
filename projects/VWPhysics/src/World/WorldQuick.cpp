#include <VWPhysics/Queries/ShapeRay.hpp>
#include <VWPhysics/World/WorldState.hpp>

#include <algorithm>

namespace vw::physics {
namespace {

/// A ball of this radius around its middle is inside the thing, or nearly.
[[nodiscard]] float inner_radius(const Shape& shape) {
    return shape.is_round() ? shape.radius : std::min({shape.half.x, shape.half.y, shape.half.z});
}

[[nodiscard]] Bounds around_way(const globe::Place& from, const Real3& way) {
    const auto most = [](const Real3& v) {
        return Real3{std::max(v.x, 0.0F), std::max(v.y, 0.0F), std::max(v.z, 0.0F)};
    };
    return Bounds::around(from, most(-way), most(way));
}

}  // namespace

/// What is long and thin and tumbles can swing its touching points away from a wall and get
/// its middle behind it in the same step, and would then be pushed out on the wrong side. So
/// no middle goes through anything that stands firm. It keeps its speed, and the next step
/// pushes it back.
void WorldState::stop_at_walls() {
    const auto& table = memory_.table;
    for (std::uint32_t i = 0; i < memory_.awake.size(); ++i) {
        const auto slot = memory_.awake[i];
        const auto& body = table.bodies[slot];
        auto& moved = motions_[i + 1].moved;
        const auto inner = inner_radius(body.shape);
        // What touches nothing has nothing in its way.
        if (is_solved_[i + 1] == 0 || !body.is_free() || moved.dot(moved) < inner * inner * 0.25F) {
            continue;
        }
        const auto& place = table.stands[slot].place;
        auto part = 1.0F;
        memory_.tree.each_meeting(around_way(place, moved), [&](std::uint32_t other) {
            const auto& wall = table.bodies[other];
            const auto* pair =
                wall.is_free() ? nullptr : memory_.pairs.find(Pair::key_of(body.card.body, wall.card.body));
            if (pair == nullptr || !pair->may_touch) {
                return;
            }
            const auto& stand = table.stands[other];
            if (const auto hit = ShapeRay::cast(wall.shape, catalogue_.hulls(), stand.turn,
                                                {Real3::from(place - stand.place), moved},
                                                catalogue_.meshes())) {
                part = std::min(part, hit->part);
            }
        });
        if (part < 1.0F) {
            const auto before = 0.2F * inner / moved.length();
            moved = moved * std::max(part - before, 0.0F);
        }
    }
}

}  // namespace vw::physics
