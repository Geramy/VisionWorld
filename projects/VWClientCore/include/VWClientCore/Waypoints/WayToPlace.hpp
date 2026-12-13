#pragma once

#include <VWClientCore/World/Scene.hpp>

#include <optional>

namespace vw::client {

/// The way to look for a place anywhere on the planet.
struct WayToPlace {
    /// From the eyes, in the scene, and as long as the way there along the ground. What lies
    /// behind the horizon is seen on the horizon, in the direction of the shortest way.
    /// `ground` is how high the land is there in the scene, where that is known.
    [[nodiscard]] static wire::Vec3 from(const wire::Vec3& eyes, const wire::WorldPosition& place, const Scene& scene,
                                         const std::optional<float>& ground);
};

}  // namespace vw::client
