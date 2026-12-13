#pragma once

#include <VWShared/Avatar/Rotation.hpp>
#include <VWShared/Avatar/Vector3.hpp>

namespace vw::pairing {

/// Where something is in a room, in metres with y up, and how it is turned.
struct Pose {
    avatar::Vector3 position;
    avatar::Rotation turn;

    [[nodiscard]] avatar::Vector3 to_room(const avatar::Vector3& in_thing) const {
        return turn.turn(in_thing) + position;
    }

    /// `room_from_a * a_from_b` is where b is in the room.
    friend Pose operator*(const Pose& a, const Pose& b) {
        return {a.to_room(b.position), a.turn * b.turn};
    }
};

}  // namespace vw::pairing
