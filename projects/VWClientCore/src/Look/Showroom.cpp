#include <VWClientCore/Look/Showroom.hpp>

#include <VWClientCore/Body/BodyMath.hpp>

#include <cmath>

namespace vw::client {
namespace {

constexpr float kMetresAway = 2.0F;
/// Past the edge of the window, to the left: the small map is at first on the right.
constexpr float kAside = body::degrees(27.0F);

PlayerStance beside(const PlayerStance& player) {
    const auto towards = player.yaw + kAside;
    return {.x = player.x - std::sin(towards) * kMetresAway,
            .z = player.z - std::cos(towards) * kMetresAway,
            .yaw = towards + body::kPi};
}

}  // namespace

void Showroom::advance(const std::optional<PlayerStance>& player, float seconds) {
    look_ = room_.look();
    const auto turned = room_.take_turn();
    if (look_ == nullptr) {
        place_.reset();
        return;
    }
    if (!place_) {
        if (!player) {
            return;
        }
        place_ = beside(*player);
        table_ = Turntable{};
    }
    table_.turn(turned);
    table_.advance(seconds);
}

std::optional<ShownFigure> Showroom::figure(const RoomPlacement& room) const {
    if (!place_) {
        return std::nullopt;
    }
    const auto at = room.to_world(*place_);
    return ShownFigure{
        .pose = {.player = ShownFigure::kId, .offset = {at.x, room.height(), at.z}, .yaw = at.yaw},
        .look = look_,
        .turned = table_.angle()};
}

}  // namespace vw::client
