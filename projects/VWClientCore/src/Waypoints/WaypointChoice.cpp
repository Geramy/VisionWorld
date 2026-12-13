#include <VWClientCore/Hud/HudSpots.hpp>
#include <VWClientCore/Waypoints/WaypointChoice.hpp>
#include <VWClientCore/Waypoints/WaypointStand.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <tuple>
#include <utility>

namespace vw::client {
namespace {

constexpr float kGap = 0.5F * HudSpots::kDegree;
/// Places as close as this lie in the same direction, and share a sign.
constexpr float kSameWay = 4.0F * HudSpots::kDegree;
/// For the number of the others, on both sides of the middle.
constexpr float kNumber = 1.0F * HudSpots::kDegree;
/// How much further apart they must be before anything changes back.
constexpr float kStaysUntil = 1.2F;
/// How much further away than its reach a place must be before its sign comes back.
constexpr float kLeftAt = 1.25F;
/// How much nearer a place counts that has a sign already.
constexpr float kStaysFor = 0.9F;

float across(const WaypointSight& one, const WaypointSight& other) {
    return std::abs(std::remainder(one.yaw - other.yaw, 2.0F * std::numbers::pi_v<float>));
}

}  // namespace

std::vector<WaypointChoice::Sign> WaypointChoice::choose(std::span<const WaypointSight> sights,
                                                         const std::optional<Waypoint::Id>& goal) {
    std::vector<Sign> signs;
    std::map<WaypointKind, std::size_t> count;
    for (const auto index : in_order(sights, goal)) {
        const auto& sight = sights[index];
        const bool is_goal = sight.id == goal;
        const auto same = std::ranges::find_if(
            signs, [&](const Sign& sign) { return is_same_way(sights[sign.sight], sight); });
        if (same != signs.end()) {
            same->others.push_back(index);
            continue;
        }
        if (!is_goal && (signs.size() >= kMostSigns || count[sight.id.kind] >= kMostOfKind)) {
            continue;
        }
        if (const auto level = free_level(signs, sights, index, goal)) {
            signs.push_back({.sight = index, .level = *level});
            ++count[sight.id.kind];
        } else {
            std::ranges::min_element(signs, {}, [&](const Sign& sign) {
                return across(sights[sign.sight], sight);
            })->others.push_back(index);
        }
    }
    known_.clear();
    for (const auto& sign : signs) {
        const Known known{.shown_by = sights[sign.sight].id, .level = sign.level};
        known_.emplace(known.shown_by, known);
        for (const auto other : sign.others) {
            known_.emplace(sights[other].id, known);
        }
    }
    return signs;
}

std::vector<std::size_t> WaypointChoice::in_order(std::span<const WaypointSight> sights,
                                                  const std::optional<Waypoint::Id>& goal) {
    std::vector<std::size_t> order;
    std::set<Waypoint::Id> reached;
    for (std::size_t index = 0; index < sights.size(); ++index) {
        const auto& sight = sights[index];
        const auto reach = sight.reach_metres * (reached_.contains(sight.id) ? kLeftAt : 1.0F);
        if (sight.metres < reach) {
            reached.insert(sight.id);
        } else {
            order.push_back(index);
        }
    }
    reached_ = std::move(reached);

    const auto rank = [&](std::size_t index) {
        const auto& sight = sights[index];
        const auto known = known_.find(sight.id);
        const bool has_sign = known != known_.end() && known->second.shown_by == sight.id;
        return std::tuple{sight.id != goal, sight.metres * (has_sign ? kStaysFor : 1.0F), sight.id};
    };
    std::ranges::sort(order, {}, rank);
    return order;
}

bool WaypointChoice::is_same_way(const WaypointSight& sign, const WaypointSight& other) const {
    const auto known = known_.find(other.id);
    const auto wider = known != known_.end() && known->second.shown_by == sign.id ? kStaysUntil : 1.0F;
    return across(sign, other) < kSameWay * wider &&
           std::abs(sign.sign_pitch() - other.sign_pitch()) < kSameWay * wider;
}

std::optional<int> WaypointChoice::free_level(std::span<const Sign> signs, std::span<const WaypointSight> sights,
                                              std::size_t index, const std::optional<Waypoint::Id>& goal) const {
    const auto& sight = sights[index];
    const auto size_of = [&](const WaypointSight& one) {
        return one.id == goal ? WaypointStand::kGoal : 1.0F;
    };
    const auto known = known_.find(sight.id);
    const auto last = known != known_.end() ? known->second.level : 0;
    for (int level = 0; level < kLevels; ++level) {
        // It comes down again only where there is room enough to stay.
        const auto wider = level < last ? kStaysUntil : 1.0F;
        const bool is_taken = std::ranges::any_of(signs, [&](const Sign& sign) {
            const auto& other = sights[sign.sight];
            const auto half = (sight.half_across + kNumber) * size_of(sight) +
                              (other.half_across + kNumber) * size_of(other) + kGap;
            const auto upwards = WaypointStand::kHalfLine * (size_of(sight) + size_of(other));
            return across(sight, other) < half * wider &&
                   std::abs(sight.sign_pitch(static_cast<float>(level)) -
                            other.sign_pitch(static_cast<float>(sign.level))) < upwards;
        });
        if (!is_taken) {
            return level;
        }
    }
    return std::nullopt;
}

}  // namespace vw::client
