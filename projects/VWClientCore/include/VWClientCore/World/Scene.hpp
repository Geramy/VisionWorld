#pragma once

#include <VWShared/Core/WorldPosition.hpp>

namespace vw::client {

/// What the app draws lies in metres around some place in the world: x to the right, y up and
/// -z ahead. This is the only one who knows how to get from there to the world and back.
class Scene {
public:
    Scene() = default;
    /// Begins at height 0 above or below `place`.
    explicit Scene(const wire::WorldPosition& place) : origin_(at_height(place, 0.0F)) {}

    [[nodiscard]] const wire::WorldPosition& origin() const { return origin_; }
    /// The same in a scene that begins above or below another place, without a jump for anyone
    /// who looks on. See SceneMove.
    [[nodiscard]] Scene moved_to(const wire::WorldPosition& place) const { return Scene{place}; }
    [[nodiscard]] bool operator==(const Scene& other) const {
        return length(offset_between(origin_, other.origin_)) == 0.0F;
    }

    /// Where a place in the world is in the scene.
    [[nodiscard]] wire::Vec3 from(const wire::WorldPosition& place) const {
        return offset_between(origin_, place);
    }
    /// Which place in the world that is.
    [[nodiscard]] wire::WorldPosition at(const wire::Vec3& in_scene) const {
        return moved_by(origin_, in_scene);
    }

    /// In the world, directions at a place count from its own north, and speeds go to its own
    /// east, up and south. In the scene they count from its axes.
    [[nodiscard]] float yaw_from(const wire::WorldPosition& /*place*/, float yaw) const { return yaw; }
    [[nodiscard]] float yaw_at(const wire::WorldPosition& /*place*/, float in_scene) const { return in_scene; }
    [[nodiscard]] wire::Vec3 speed_from(const wire::WorldPosition& /*place*/, const wire::Vec3& speed) const {
        return speed;
    }

private:
    wire::WorldPosition origin_{};
};

}  // namespace vw::client
