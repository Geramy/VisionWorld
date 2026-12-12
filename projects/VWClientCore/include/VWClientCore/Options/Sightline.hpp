#pragma once

#include <VWClientCore/Movement/Ray.hpp>
#include <VWClientCore/Movement/RoomPlacement.hpp>

namespace vw::client {

/// A look into the world, in metres from its origin.
class Sightline {
public:
    /// `ray` is in the player's room, which stands at `room`.
    Sightline(const Ray& ray, const RoomPlacement& room);

    /// The point that is `metres` along it.
    [[nodiscard]] wire::Vec3 at(float metres) const;

    /// How far along it passes an upright figure, with its feet at `feet`. Negative
    /// when it does not.
    [[nodiscard]] float meets(const wire::Vec3& feet, float height, float radius) const;

private:
    Ray ray_;
};

}  // namespace vw::client
