#pragma once

#include <VWClientCore/World/PlayerStance.hpp>
#include <VWSchemas/common/Space_generated.h>

namespace vw::client {

/// Where the player's real room stands in the world. Walking with a hand moves the
/// room; walking with one's feet moves the player within it.
class RoomPlacement {
public:
    [[nodiscard]] PlayerStance to_world(const PlayerStance& in_room) const;
    /// Where a place in the world is in the room.
    [[nodiscard]] wire::Vec3 to_room(const wire::Vec3& place) const;

    void move_by(float x, float z);
    /// Turns the room around the player, who stays in the same place.
    void turn_about(const PlayerStance& in_room, float angle);
    /// Moves the room so that the player stands at a place in the world.
    void put(const PlayerStance& in_room, float x, float z);
    void set_height(float height) { height_ = height; }

    /// The room's origin, with its floor at `height`.
    [[nodiscard]] float x() const { return x_; }
    [[nodiscard]] float z() const { return z_; }
    [[nodiscard]] float height() const { return height_; }
    [[nodiscard]] float yaw() const { return yaw_; }

private:
    float x_ = 0.0F;
    float z_ = 0.0F;
    float height_ = 0.0F;
    float yaw_ = 0.0F;
};

}  // namespace vw::client
