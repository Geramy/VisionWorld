#pragma once

#include <VWClientCore/Movement/Ray.hpp>
#include <VWClientCore/Movement/RoomPlacement.hpp>
#include <VWClientCore/View/HeadPose.hpp>
#include <VWClientCore/World/Scene.hpp>
#include <VWShared/Core/WorldPosition.hpp>

namespace vw::client {

/// A place on the ground whose options are open while the player walks.
class FollowedPlace {
public:
    /// Whoever walks further than this is done with it.
    static constexpr float kFurthestWalkMetres = 20.0F;

    /// `look` goes there from the eyes, and the player is `here`.
    FollowedPlace(const wire::WorldPosition& place, const wire::WorldPosition& here,
                  const Ray& look)
        : place_(place), began_(here), look_(look) {}

    /// False when they have walked away. `room` is in `scene`.
    [[nodiscard]] bool update(const RoomPlacement& room, const HeadPose& head,
                              const wire::WorldPosition& here, const Scene& scene);

    /// From the eyes to the place, in the player's room.
    [[nodiscard]] const Ray& look() const { return look_; }

private:
    wire::WorldPosition place_;
    wire::WorldPosition began_;
    Ray look_;
};

}  // namespace vw::client
