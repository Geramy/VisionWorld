#pragma once

#include <VWPhysics/Contacts/IPolytope.hpp>
#include <VWPhysics/Core/Turn.hpp>
#include <VWPhysics/Shapes/Hull.hpp>

namespace vw::physics {

/// A hull where it stands, `size` times as large as it was made.
class HullPolytope : public IPolytope<HullPolytope> {
public:
    static constexpr bool kIsEven = false;

    HullPolytope(const Hull& hull, float size, const Real3& middle, const Turn& turn)
        : hull_(hull), size_(size), middle_(middle), turn_(turn), back_(turn.back()) {}

private:
    friend class IPolytope<HullPolytope>;

    [[nodiscard]] std::size_t do_axis_count() const { return hull_.side_count; }
    [[nodiscard]] Real3 do_axis(std::size_t i) const { return turn_.apply(hull_.sides[i].normal); }
    [[nodiscard]] std::size_t do_edge_count() const { return hull_.direction_count; }
    [[nodiscard]] Real3 do_edge(std::size_t i) const { return turn_.apply(hull_.directions[i]); }

    [[nodiscard]] float do_reach(const Real3& way) const {
        const auto own = back_.apply(way);
        return hull_.corners[furthest(own)].dot(own) * size_;
    }
    [[nodiscard]] Real3 do_corner_towards(const Real3& way) const {
        return corner(furthest(back_.apply(way)));
    }
    [[nodiscard]] Face do_face_towards(const Real3& way) const;
    [[nodiscard]] Segment do_edge_towards(std::size_t i, const Real3& way) const;

    [[nodiscard]] Real3 corner(std::size_t i) const {
        return middle_ + turn_.apply(hull_.corners[i] * size_);
    }
    [[nodiscard]] std::size_t furthest(const Real3& own) const {
        std::size_t best = 0;
        auto most = hull_.corners[0].dot(own);
        for (std::size_t i = 1; i < hull_.corner_count; ++i) {
            const auto along = hull_.corners[i].dot(own);
            if (along > most) {
                most = along;
                best = i;
            }
        }
        return best;
    }

    const Hull& hull_;
    float size_;
    Real3 middle_;
    Turn turn_;
    Turn back_;
};

}  // namespace vw::physics
