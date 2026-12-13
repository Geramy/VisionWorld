#include <VWClientCore/Options/FollowedPerson.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace vw::client {

FollowedPerson::FollowedPerson(PlayerId player, const Ray& look, float metres_away)
    : player_(player), look_(look), metres_away_(metres_away) {}

bool FollowedPerson::update(std::span<const AvatarPose> people, const RoomPlacement& room,
                            const HeadPose& head, float seconds) {
    constexpr float kChestMetres = 1.2F;
    /// Wider than one sees, so that a glance aside loses nobody.
    constexpr float kOutOfView = 60.0F * std::numbers::pi_v<float> / 180.0F;
    constexpr float kEaseSeconds = 0.15F;
    constexpr float kNearestMetres = 0.1F;

    const auto person = std::ranges::find(people, player_, &AvatarPose::player);
    if (person == people.end()) {
        return false;
    }
    const auto feet = room.to_room(person->offset);
    const wire::Vec3 way{feet.x() - head.x, feet.y() + kChestMetres * person->scale - head.y,
                         feet.z() - head.z};
    const auto yaw = std::atan2(-way.x(), -way.z());
    const auto aside = std::remainder(yaw - head.yaw, 2.0F * std::numbers::pi_v<float>);
    if (std::abs(aside) > kOutOfView) {
        return false;
    }
    const auto metres = std::max(std::hypot(way.x(), way.y(), way.z()), kNearestMetres);
    const auto part = 1.0F - std::exp(-seconds / kEaseSeconds);
    const auto& before = look_.direction;
    const auto eased = [&](float from, float to) { return from + (to / metres - from) * part; };
    const wire::Vec3 along{eased(before.x(), way.x()), eased(before.y(), way.y()),
                           eased(before.z(), way.z())};
    const auto length = std::max(std::hypot(along.x(), along.y(), along.z()), 1e-3F);
    look_ = {{head.x, head.y, head.z},
             {along.x() / length, along.y() / length, along.z() / length}};
    metres_away_ += (metres - metres_away_) * part;
    half_width_ = kHalfWidthMetres * person->scale;
    return true;
}

}  // namespace vw::client
