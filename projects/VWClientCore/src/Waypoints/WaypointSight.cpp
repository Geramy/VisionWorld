#include <VWClientCore/Hud/HudSpots.hpp>
#include <VWClientCore/Waypoints/WaypointSight.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

/// From the width of letters, as signs are chosen before they are painted. See WaypointPainter.
float half_across(const Waypoint& waypoint) {
    constexpr float kRest = 4.9F * HudSpots::kDegree;
    constexpr float kLetter = 0.6F * HudSpots::kDegree;
    /// The second line has smaller ones.
    constexpr float kSmaller = 0.78F;
    constexpr float kMostLetters = 25.0F;
    /// Such as "in City · 3.2 mi".
    constexpr float kAroundCity = 12.0F;
    const auto letters = [](const std::string& text) {
        constexpr auto kContinues = 0x80;
        return static_cast<float>(
            std::ranges::count_if(text, [](char byte) { return (byte & 0xC0) != kContinues; }));
    };
    const auto second = waypoint.city.empty() ? 0.0F : (letters(waypoint.city) + kAroundCity) * kSmaller;
    const auto first = std::min(letters(waypoint.name), kMostLetters);
    return (kRest + kLetter * std::max(first, second)) / 2.0F;
}

}  // namespace

WaypointSight WaypointSight::of(const Waypoint& waypoint, const wire::Vec3& towards, float metres) {
    return {.id = waypoint.id,
            .metres = metres,
            .reach_metres = waypoint.reach_metres,
            .yaw = std::atan2(-towards.x(), -towards.z()),
            .pitch = std::atan2(towards.y(), std::hypot(towards.x(), towards.z())),
            .half_across = client::half_across(waypoint)};
}

float WaypointSight::sign_pitch(float level) const {
    constexpr float kAbovePlace = 4 * HudSpots::kDegree;
    constexpr float kAboveFaces = 6 * HudSpots::kDegree;
    constexpr float kHighest = 60 * HudSpots::kDegree;
    return std::clamp(pitch + kAbovePlace, kAboveFaces, kHighest) + level * kLevel;
}

}  // namespace vw::client
