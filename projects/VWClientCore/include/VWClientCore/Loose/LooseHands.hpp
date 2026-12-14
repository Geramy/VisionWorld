#pragma once

#include <VWClientCore/Loose/DeviceLand.hpp>
#include <VWClientCore/Loose/HeldThing.hpp>
#include <VWClientCore/Loose/OwnThings.hpp>
#include <VWClientCore/Movement/HandPlaces.hpp>
#include <VWClientCore/Movement/RoomPlacement.hpp>
#include <VWClientCore/World/PlayerStance.hpp>
#include <VWClientCore/World/Scene.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <optional>

namespace vw::client {

/// One room hand position as the loose world's `HandPlace` in the world.
[[nodiscard]] inline HandPlace loose_hand(const wire::Vec3& in_room, const RoomPlacement& room,
                                          const Scene& scene) {
    PlayerStance in_room_stance{};
    in_room_stance.x = in_room.x();
    in_room_stance.z = in_room.z();
    const auto world = room.to_world(in_room_stance);
    const auto place = place_of(scene.at(wire::Vec3{world.x, in_room.y(), world.z}));
    return HandPlace{.place = place, .turn = physics::Turn{}};
}

/// The two hands as the loose world wants them, or nothing while they are not tracked.
[[nodiscard]] inline std::optional<OwnThings<DeviceLand>::Hands> loose_hands(const HandPlaces& places,
                                                                             const RoomPlacement& room,
                                                                             const Scene& scene) {
    if (!places.is_tracking || !places.left || !places.right) {
        return std::nullopt;
    }
    OwnThings<DeviceLand>::Hands hands{};
    hands[0] = loose_hand(*places.left, room, scene);
    hands[1] = loose_hand(*places.right, room, scene);
    return hands;
}

/// The feet of the player as a place in the world, from where their room stands.
[[nodiscard]] inline globe::Place loose_feet(const PlayerStance& stance, const RoomPlacement& room,
                                             const Scene& scene) {
    const auto standing = room.to_world(stance);
    return place_of(scene.at(wire::Vec3{standing.x, 0, standing.z}));
}

}  // namespace vw::client
