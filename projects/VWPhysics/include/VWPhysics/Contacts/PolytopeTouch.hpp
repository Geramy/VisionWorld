#pragma once

#include <VWPhysics/Contacts/FaceClip.hpp>
#include <VWPhysics/Contacts/IPolytope.hpp>
#include <VWPhysics/Contacts/PointPile.hpp>

#include <cmath>
#include <limits>

namespace vw::physics {

/// Two shapes with flat sides: looks for the direction in which they overlap least, as in
/// Gregorius, The Separating Axis Test between Convex Polyhedra (2013), and then for the
/// points where they meet.
template <Polytope A, Polytope B>
class PolytopeTouch {
public:
    PolytopeTouch(const A& a, const B& b, float margin)
        : a_(a), b_(b), way_(b.middle() - a.middle()), margin_(margin) {}

    /// Writes the normal and points. False when they are further apart than the margin.
    [[nodiscard]] bool find(Manifold& manifold) {
        if (!look_along_sides() || !look_along_edges()) {
            return false;
        }
        // Sides hold a thing with several points, so an edge has to be clearly better.
        constexpr float kEdgeBonus = 0.002F;
        constexpr float kOtherBonus = 0.001F;
        const auto best_side = side_a_.gap > side_b_.gap ? side_a_.gap : side_b_.gap;
        if (edge_.gap > best_side + kEdgeBonus) {
            meet_at_edges(manifold);
            return true;
        }
        PointPile points;
        if (side_b_.gap > side_a_.gap + kOtherBonus) {
            manifold.normal = -side_b_.normal;
            FaceClip::add_points(b_.face_towards(side_b_.normal), a_.face_towards(-side_b_.normal),
                                 margin_, {kFromB, kFromB}, points);
        } else {
            manifold.normal = side_a_.normal;
            FaceClip::add_points(a_.face_towards(side_a_.normal), b_.face_towards(-side_a_.normal),
                                 margin_, {}, points);
        }
        points.reduce_into(manifold);
        return manifold.count > 0;
    }

private:
    static constexpr std::uint32_t kFromB = 1U << 20U;
    static constexpr std::uint32_t kFromEdges = 1U << 21U;
    static constexpr float kNever = -std::numeric_limits<float>::max();

    struct Best {
        float gap = kNever;
        /// Out of the shape it belongs to; for edges from a to b.
        Real3 normal;
        std::size_t edge_a = 0;
        std::size_t edge_b = 0;
    };

    /// The room between the two along `normal`, which leads from a to b.
    [[nodiscard]] float gap_along(const Real3& normal) const {
        return way_.dot(normal) - a_.reach(normal) - b_.reach(-normal);
    }

    template <typename Shape>
    [[nodiscard]] bool look(const Shape& shape, float sense, Best& best) const {
        for (std::size_t i = 0; i < shape.axis_count(); ++i) {
            auto normal = shape.axis(i);
            if (Shape::kIsEven && way_.dot(normal) * sense < 0.0F) {
                normal = -normal;
            }
            const auto gap = gap_along(normal * sense);
            if (gap > margin_) {
                return false;
            }
            if (gap > best.gap) {
                best = {gap, normal, 0, 0};
            }
        }
        return true;
    }

    [[nodiscard]] bool look_along_sides() {
        return look(a_, 1.0F, side_a_) && look(b_, -1.0F, side_b_);
    }

    [[nodiscard]] bool look_along_edges() {
        constexpr float kParallel = 1.0e-4F;
        for (std::size_t i = 0; i < a_.edge_count(); ++i) {
            for (std::size_t j = 0; j < b_.edge_count(); ++j) {
                const auto across = a_.edge(i).cross(b_.edge(j));
                const auto squared = across.dot(across);
                if (squared < kParallel) {
                    continue;
                }
                auto normal = across * (1.0F / std::sqrt(squared));
                if (way_.dot(normal) < 0.0F) {
                    normal = -normal;
                }
                auto gap = gap_along(normal);
                if constexpr (!A::kIsEven || !B::kIsEven) {
                    const auto other = gap_along(-normal);
                    if (other > gap) {
                        gap = other;
                        normal = -normal;
                    }
                }
                if (gap > margin_) {
                    return false;
                }
                if (gap > edge_.gap) {
                    edge_ = {gap, normal, i, j};
                }
            }
        }
        return true;
    }

    void meet_at_edges(Manifold& manifold) const {
        const auto on_a = a_.edge_towards(edge_.edge_a, edge_.normal);
        const auto on_b = b_.edge_towards(edge_.edge_b, -edge_.normal);
        const auto parts = nearest_parts(on_a, on_b);
        manifold.normal = edge_.normal;
        manifold.count = 1;
        manifold.points[0] = {(on_a.at(parts.a) + on_b.at(parts.b)) * 0.5F, edge_.gap, 0.0F,
                              kFromEdges + static_cast<std::uint32_t>(edge_.edge_a * 64 +
                                                                      edge_.edge_b),
                              0.0F, 0.0F};
    }

    const A& a_;
    const B& b_;
    Real3 way_;
    float margin_;
    Best side_a_;
    Best side_b_;
    Best edge_;
};

}  // namespace vw::physics
