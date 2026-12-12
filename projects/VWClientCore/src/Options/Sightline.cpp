#include <VWClientCore/Options/Sightline.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

Ray into_world(const Ray& ray, const RoomPlacement& room) {
    const auto c = std::cos(room.yaw());
    const auto s = std::sin(room.yaw());
    const auto turned = [&](const wire::Vec3& v) {
        return wire::Vec3{v.x() * c + v.z() * s, v.y(), v.z() * c - v.x() * s};
    };
    const auto origin = turned(ray.origin);
    return {{origin.x() + room.x(), origin.y() + room.height(), origin.z() + room.z()},
            turned(ray.direction)};
}

}  // namespace

Sightline::Sightline(const Ray& ray, const RoomPlacement& room) : ray_(into_world(ray, room)) {}

wire::Vec3 Sightline::at(float metres) const {
    const auto& from = ray_.origin;
    const auto& along = ray_.direction;
    return {from.x() + along.x() * metres, from.y() + along.y() * metres,
            from.z() + along.z() * metres};
}

float Sightline::meets(const wire::Vec3& feet, float height, float radius) const {
    constexpr float kMiss = -1.0F;
    /// Looking straight up or down there is no side to pass.
    constexpr float kLevel = 1e-4F;
    const auto& along = ray_.direction;
    const auto level = along.x() * along.x() + along.z() * along.z();
    if (level < kLevel) {
        return kMiss;
    }
    const auto nearest = ((feet.x() - ray_.origin.x()) * along.x() +
                          (feet.z() - ray_.origin.z()) * along.z()) /
                         level;
    const auto point = at(nearest);
    const bool is_beside = std::hypot(point.x() - feet.x(), point.z() - feet.z()) > radius;
    const bool is_above_or_below =
        point.y() < feet.y() - radius || point.y() > feet.y() + height + radius;
    return nearest < 0.0F || is_beside || is_above_or_below ? kMiss : nearest;
}

}  // namespace vw::client
