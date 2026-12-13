#include <VWClientCore/Movement/RoomPlacement.hpp>

#include <cmath>
#include <numbers>

namespace vw::client {

PlayerStance RoomPlacement::to_world(const PlayerStance& in_room) const {
    constexpr auto kFullTurn = 2.0F * std::numbers::pi_v<float>;
    const auto c = std::cos(yaw_);
    const auto s = std::sin(yaw_);
    return {x_ + in_room.x * c + in_room.z * s, z_ + in_room.z * c - in_room.x * s,
            std::remainder(in_room.yaw + yaw_, kFullTurn)};
}

wire::Vec3 RoomPlacement::to_room(const wire::Vec3& place) const {
    const auto c = std::cos(yaw_);
    const auto s = std::sin(yaw_);
    const auto x = place.x() - x_;
    const auto z = place.z() - z_;
    return {x * c - z * s, place.y() - height_, z * c + x * s};
}

void RoomPlacement::move_by(float x, float z) {
    x_ += x;
    z_ += z;
}

void RoomPlacement::turn_about(const PlayerStance& in_room, float angle) {
    const auto before = to_world(in_room);
    yaw_ += angle;
    put(in_room, before.x, before.z);
}

void RoomPlacement::put(const PlayerStance& in_room, float x, float z) {
    const auto now = to_world(in_room);
    move_by(x - now.x, z - now.z);
}

}  // namespace vw::client
