#pragma once

#include <VWPhysics/Core/Real3.hpp>
#include <VWPhysics/Core/Turn.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace vw::physics {

/// What a sheet pulled tight around some points would look like. Its middle is that of its
/// mass and its axes are those about which it turns most evenly, so both differ from the
/// points it was made from: see `middle` and `turn`. Flat, so that a graphics chip can read it.
struct Hull {
    static constexpr std::size_t kMostCorners = 32;
    static constexpr std::size_t kMostFaces = 32;
    static constexpr std::size_t kMostFaceCorners = 12;
    /// Corners and sides together decide how many edges there can be (Euler).
    static constexpr std::size_t kMostEdges = kMostCorners + kMostFaces - 2;

    struct Side {
        Real3 normal;
        /// Seen from outside against the clock.
        std::array<std::uint8_t, kMostFaceCorners> corners{};
        std::uint32_t count = 0;
    };
    struct Edge {
        std::uint8_t from = 0;
        std::uint8_t to = 0;
        std::uint8_t direction = 0;
    };

    std::array<Real3, kMostCorners> corners{};
    std::array<Side, kMostFaces> sides{};
    std::array<Edge, kMostEdges> edges{};
    /// Edges that lie side by side share one.
    std::array<Real3, kMostEdges> directions{};
    std::uint32_t corner_count = 0;
    std::uint32_t side_count = 0;
    std::uint32_t edge_count = 0;
    std::uint32_t direction_count = 0;

    /// Half the size of a box around it and its middle, in its own axes.
    Real3 half;
    float reach = 0.0F;
    float cubic_metres = 0.0F;
    /// About its own axes, for one kilogram.
    Real3 inertia;

    /// Where its middle lies among the points it was made from, and how its axes are turned.
    Real3 middle;
    Turn turn;
};

/// The hulls of a world, by the number in their Shape.
using Hulls = std::span<const Hull>;

}  // namespace vw::physics
