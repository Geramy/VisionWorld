#include <VWPhysics/Contacts/HullPolytope.hpp>

#include <algorithm>

namespace vw::physics {

Face HullPolytope::do_face_towards(const Real3& way) const {
    // The side that looks most that way need not have the corner that reaches furthest, and
    // without that one a thing would sink in before anything holds it.
    const auto own = back_.apply(way);
    const auto peak = furthest(own);
    std::size_t best = 0;
    auto most = -2.0F;
    for (std::size_t i = 0; i < hull_.side_count; ++i) {
        const auto& candidate = hull_.sides[i];
        const auto along = candidate.normal.dot(own);
        const auto last = candidate.corners.begin() + candidate.count;
        if (along > most && std::find(candidate.corners.begin(), last, peak) != last) {
            most = along;
            best = i;
        }
    }
    const auto& side = hull_.sides[best];
    Face face;
    face.normal = turn_.apply(side.normal);
    face.count = side.count;
    for (std::uint32_t i = 0; i < side.count; ++i) {
        face.corners[i] = corner(side.corners[i]);
        face.marks[i] = side.corners[i];
    }
    return face;
}

Segment HullPolytope::do_edge_towards(std::size_t i, const Real3& way) const {
    const auto own = back_.apply(way);
    const Hull::Edge* best = nullptr;
    float most = 0.0F;
    for (std::uint32_t k = 0; k < hull_.edge_count; ++k) {
        const auto& edge = hull_.edges[k];
        const auto along = (hull_.corners[edge.from] + hull_.corners[edge.to]).dot(own);
        if (edge.direction == i && (best == nullptr || along > most)) {
            most = along;
            best = &edge;
        }
    }
    return {corner(best->from), corner(best->to)};
}

}  // namespace vw::physics
