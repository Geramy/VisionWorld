#include <VWPhysics/Contacts/PairContactsJob.hpp>
#include <VWPhysics/Contacts/ShapeTouch.hpp>
#include <VWPhysics/Contacts/Surface.hpp>
#include <VWPhysics/Ground/GroundTouch.hpp>

namespace vw::physics {
namespace {

[[nodiscard]] float rolling_radius(const Shape& a, const Shape& b) {
    const auto ra = a.is_round() ? a.radius : 0.0F;
    const auto rb = b.is_round() ? b.radius : 0.0F;
    return ra > rb ? ra : rb;
}

}  // namespace

void PairContactsJob::work(const Share& share) const {
    for (auto i = share.first; i < share.last; ++i) {
        const auto& pair = pairs[wanted[i]];
        auto& kept = manifolds[pair.manifold];
        if (!pair.may_touch) {
            kept.count = 0;
            continue;
        }
        const auto& a = bodies[pair.a];
        const auto& b = bodies[pair.b];
        Manifold now;
        now.offset = Real3::from(stands[pair.b].place - stands[pair.a].place);
        const auto travel = (flights[pair.b].speed - flights[pair.a].speed) * seconds;
        const auto margin = GroundTouch::kMargin + travel.length();
        const auto furthest = a.shape.reach + b.shape.reach + margin;
        if (now.offset.dot(now.offset) <= furthest * furthest &&
            ShapeTouch::find(a.shape, stands[pair.a].turn, b.shape, stands[pair.b].turn, hulls,
                             margin, now, meshes)) {
            Surface::between(materials[static_cast<std::size_t>(a.material)],
                             materials[static_cast<std::size_t>(b.material)])
                .write_to(now, rolling_radius(a.shape, b.shape));
            now.remember(kept);
        } else {
            now.count = 0;
        }
        kept = now;
    }
}

}  // namespace vw::physics
