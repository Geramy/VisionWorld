#include <VWScanCore/Guidance/ViewRing.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

namespace vw::scan {
namespace {

using avatar::Vector3;

constexpr float kFullTurn = 2.0F * std::numbers::pi_v<float>;
constexpr float kOneDirection = kFullTurn / static_cast<float>(ViewRing::kDirections);
constexpr float kDegree = kFullTurn / 360.0F;

/// How far up a camera looks down from, in the middle of each height.
constexpr std::array<float, ViewRing::kHeights> kRise{5.0F * kDegree, 30.0F * kDegree,
                                                     55.0F * kDegree};
constexpr float kBetweenHeights = 12.5F * kDegree;
/// Nobody can say from which side a picture from straight above was taken.
constexpr float kTooSteep = 80.0F * kDegree;

}  // namespace

ViewRing::ViewRing(const Vector3& middle, float distance) : middle_(middle), distance_(distance) {}

std::optional<ViewRing::Place> ViewRing::place_of(const Vector3& camera) const {
    const Vector3 away = camera - middle_;
    const float flat = std::hypot(away.x, away.z);
    const float rise = std::atan2(away.y, flat);
    if (!(std::hypot(flat, away.y) > distance_ * 0.1F) || std::abs(rise) > kTooSteep) {
        return std::nullopt;
    }
    Place place;
    while (place.height + 1 < kHeights && rise > kRise[place.height] + kBetweenHeights) {
        ++place.height;
    }
    const float turn = std::atan2(away.z, away.x) / kOneDirection;
    const auto around = static_cast<int>(std::lround(turn)) + static_cast<int>(kDirections);
    place.direction = static_cast<std::size_t>(around) % kDirections;
    return place;
}

bool ViewRing::add_picture(const Vector3& camera) {
    const std::optional<Place> place = place_of(camera);
    if (!place || has(*place)) {
        return false;
    }
    seen_[place->height][place->direction] = true;
    return true;
}

bool ViewRing::has(const Place& place) const {
    return seen_.at(place.height).at(place.direction);
}

std::size_t ViewRing::covered() const {
    std::size_t count = 0;
    for (const auto& height : seen_) {
        count += static_cast<std::size_t>(std::ranges::count(height, true));
    }
    return count;
}

Vector3 ViewRing::marker(const Place& place) const {
    const float rise = kRise.at(place.height);
    const float turn = static_cast<float>(place.direction) * kOneDirection;
    const float flat = distance_ * std::cos(rise);
    return middle_ +
           Vector3{flat * std::cos(turn), distance_ * std::sin(rise), flat * std::sin(turn)};
}

std::optional<ViewRing::Place> ViewRing::nearest_missing(const Vector3& camera) const {
    std::optional<Place> nearest;
    float shortest = std::numeric_limits<float>::infinity();
    for (std::size_t height = 0; height < kHeights; ++height) {
        for (std::size_t direction = 0; direction < kDirections; ++direction) {
            const Place place{height, direction};
            const Vector3 way = marker(place) - camera;
            const float length = std::hypot(way.x, way.y, way.z);
            if (!has(place) && length < shortest) {
                shortest = length;
                nearest = place;
            }
        }
    }
    return nearest;
}

}  // namespace vw::scan
