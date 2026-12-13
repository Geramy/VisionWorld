#pragma once

#include <VWPhysics/Contacts/IPolytope.hpp>
#include <VWPhysics/Core/Turn.hpp>

#include <cmath>

namespace vw::physics {

class BoxPolytope : public IPolytope<BoxPolytope> {
public:
    static constexpr bool kIsEven = true;

    BoxPolytope(const Real3& half, const Real3& middle, const Turn& turn)
        : middle_(middle),
          half_{half.x, half.y, half.z},
          axes_{turn.apply({1.0F, 0.0F, 0.0F}), turn.apply({0.0F, 1.0F, 0.0F}),
                turn.apply({0.0F, 0.0F, 1.0F})} {}

private:
    friend class IPolytope<BoxPolytope>;

    [[nodiscard]] std::size_t do_axis_count() const { return 3; }
    [[nodiscard]] Real3 do_axis(std::size_t i) const { return axes_[i]; }
    [[nodiscard]] std::size_t do_edge_count() const { return 3; }
    [[nodiscard]] Real3 do_edge(std::size_t i) const { return axes_[i]; }

    [[nodiscard]] float do_reach(const Real3& way) const {
        return std::fabs(way.dot(axes_[0])) * half_[0] + std::fabs(way.dot(axes_[1])) * half_[1] +
               std::fabs(way.dot(axes_[2])) * half_[2];
    }

    [[nodiscard]] Real3 do_corner_towards(const Real3& way) const {
        auto corner = middle_;
        for (std::size_t i = 0; i < 3; ++i) {
            corner += side(i, way);
        }
        return corner;
    }

    [[nodiscard]] Face do_face_towards(const Real3& way) const {
        std::size_t best = 0;
        float most = -1.0F;
        for (std::size_t i = 0; i < 3; ++i) {
            const auto along = std::fabs(way.dot(axes_[i]));
            if (along > most) {
                most = along;
                best = i;
            }
        }
        const bool is_front = way.dot(axes_[best]) >= 0.0F;
        const auto second = (best + 1) % 3;
        const auto third = (best + 2) % 3;
        Face face;
        face.normal = is_front ? axes_[best] : -axes_[best];
        face.count = 4;
        const auto centre = middle_ + face.normal * half_[best];
        constexpr std::array<float, 4> kU{1.0F, -1.0F, -1.0F, 1.0F};
        constexpr std::array<float, 4> kV{1.0F, 1.0F, -1.0F, -1.0F};
        for (std::size_t i = 0; i < 4; ++i) {
            // Looked at from the other end the order turns around.
            const auto k = is_front ? i : 3 - i;
            face.corners[i] = centre + axes_[second] * (kU[k] * half_[second]) +
                              axes_[third] * (kV[k] * half_[third]);
            face.marks[i] = (is_front ? 1U << best : 0U) | (kU[k] > 0.0F ? 1U << second : 0U) |
                            (kV[k] > 0.0F ? 1U << third : 0U);
        }
        return face;
    }

    [[nodiscard]] Segment do_edge_towards(std::size_t i, const Real3& way) const {
        const auto centre = middle_ + side((i + 1) % 3, way) + side((i + 2) % 3, way);
        return {centre - axes_[i] * half_[i], centre + axes_[i] * half_[i]};
    }

    [[nodiscard]] Real3 side(std::size_t i, const Real3& way) const {
        return axes_[i] * (way.dot(axes_[i]) >= 0.0F ? half_[i] : -half_[i]);
    }

    Real3 middle_;
    std::array<float, 3> half_;
    std::array<Real3, 3> axes_;
};

}  // namespace vw::physics
