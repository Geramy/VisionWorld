#pragma once

#include <VWClientCore/Movement/Ray.hpp>

#include <cstdint>
#include <optional>

namespace vw::client {

/// A round surface that someone can look at and pinch, in metres in their room.
struct RoundTarget {
    wire::Vec3 centre;
    /// From the centre to the rim, at right angles.
    wire::Vec3 right;
    wire::Vec3 up;
    /// Its name among the GazeAreas, and 0 without one.
    std::uint64_t area = 0;

    /// Where on it someone looked, in radii from the centre.
    struct Spot {
        float right = 0.0F;
        float up = 0.0F;
    };

    /// Empty when they looked past it. `margin` widens it, in radii, because eyes do
    /// not aim exactly.
    [[nodiscard]] std::optional<Spot> hit(const Ray& ray, float margin = 0.0F) const;
};

}  // namespace vw::client
