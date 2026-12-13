#pragma once

#include <VWPhysics/Contacts/Segment.hpp>
#include <VWPhysics/Core/Real3.hpp>

#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>

namespace vw::physics {

/// A flat side with its corners in order, seen from outside against the clock.
struct Face {
    /// Two sides of hulls with the most corners cut each other to twice as many.
    static constexpr std::size_t kMostCorners = 24;

    Real3 normal;
    std::array<Real3, kMostCorners> corners{};
    /// Which corner of the whole shape each one is.
    std::array<std::uint32_t, kMostCorners> marks{};
    std::size_t count = 0;
};

/// CRTP base of shapes with flat sides, standing in some common axes. Derived provides:
///   std::size_t do_axis_count() const;   Real3 do_axis(std::size_t i) const;
///   std::size_t do_edge_count() const;   Real3 do_edge(std::size_t i) const;
///   float do_reach(const Real3& way) const;
///   Real3 do_corner_towards(const Real3& way) const;
///   Face do_face_towards(const Real3& way) const;
///   Segment do_edge_towards(std::size_t i, const Real3& way) const;
/// Axes are the directions of the sides and edges those of the edges, each with length 1.
/// A shape that looks the same from both ends of every axis names each only once and has
/// kIsEven.
template <typename Derived>
class IPolytope {
public:
    [[nodiscard]] const Real3& middle() const { return self().middle_; }
    [[nodiscard]] std::size_t axis_count() const { return self().do_axis_count(); }
    [[nodiscard]] Real3 axis(std::size_t i) const { return self().do_axis(i); }
    [[nodiscard]] std::size_t edge_count() const { return self().do_edge_count(); }
    [[nodiscard]] Real3 edge(std::size_t i) const { return self().do_edge(i); }
    /// How far it goes from its middle along `way`.
    [[nodiscard]] float reach(const Real3& way) const { return self().do_reach(way); }
    [[nodiscard]] Real3 corner_towards(const Real3& way) const {
        return self().do_corner_towards(way);
    }
    [[nodiscard]] Face face_towards(const Real3& way) const { return self().do_face_towards(way); }
    /// The edge of direction i that is furthest along `way`.
    [[nodiscard]] Segment edge_towards(std::size_t i, const Real3& way) const {
        return self().do_edge_towards(i, way);
    }

private:
    friend Derived;
    IPolytope() = default;

    [[nodiscard]] const Derived& self() const { return static_cast<const Derived&>(*this); }
};

template <typename T>
concept Polytope = std::derived_from<T, IPolytope<T>> && requires {
    { T::kIsEven } -> std::convertible_to<bool>;
};

}  // namespace vw::physics
