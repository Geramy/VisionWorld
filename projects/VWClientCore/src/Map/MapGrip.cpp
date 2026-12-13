#include <VWClientCore/Map/MapGrip.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace vw::client {
namespace {

const Pinch* find(const HeldPinches& held, std::uint32_t number) {
    for (const auto* pinch : {&held.walking, &held.other}) {
        if (*pinch && (*pinch)->number == number) {
            return &**pinch;
        }
    }
    return nullptr;
}

float distance(const Pinch& a, const Pinch& b) {
    return std::hypot(a.x - b.x, a.y - b.y, a.z - b.z);
}

Pinch between(const Pinch& a, const Pinch& b) {
    return {.x = (a.x + b.x) / 2, .y = (a.y + b.y) / 2, .z = (a.z + b.z) / 2};
}

MapPoint pull_from(const Pinch& from, const Pinch& to, const RoundTarget& map) {
    const auto along = [&](const wire::Vec3& side) {
        const auto squared = side.x() * side.x() + side.y() * side.y() + side.z() * side.z();
        return MapGrip::kPullGain *
               ((to.x - from.x) * side.x() + (to.y - from.y) * side.y() + (to.z - from.z) * side.z()) /
               squared;
    };
    return {along(map.right), along(map.up)};
}

}  // namespace

void MapGrip::grab(const Pinch& pinch, const RoundTarget::Spot& spot) {
    auto& free = hands_[0] ? hands_[1] : hands_[0];
    free = Hand{.start = pinch, .now = pinch, .spot = {spot.right, spot.up}};
}

MapGrip::Change MapGrip::update(const HeldPinches& held, const RoundTarget& map, float seconds) {
    let_go(held);
    if (!hands_[0]) {
        return {};
    }
    const auto first = *find(held, hands_[0]->now.number);
    if (!hands_[1]) {
        return pull_with_one(*hands_[0], first, map, seconds);
    }
    return pull_with_two({first, *find(held, hands_[1]->now.number)}, map);
}

MapGrip::Hold MapGrip::hold() const {
    const auto& hand = hands_[0];
    if (!hand || hands_[1] || hand->is_pulling || hand->is_spent ||
        hand->start.use == PinchUse::Moves) {
        return {};
    }
    return {hand->seconds, hand->start.ray};
}

void MapGrip::let_go(const HeldPinches& held) {
    for (auto& hand : hands_) {
        if (hand && find(held, hand->now.number) == nullptr) {
            hand.reset();
        }
    }
    if (!hands_[0]) {
        std::swap(hands_[0], hands_[1]);
    }
}

MapGrip::Change MapGrip::pull_with_one(Hand& hand, const Pinch& now, const RoundTarget& map,
                                       float seconds) {
    const auto before = std::exchange(hand.now, now);
    // The hand that walks only helps the other one to spread the map.
    if (hand.is_spent || hand.start.use == PinchUse::Moves) {
        return {};
    }
    if (hand.is_pulling) {
        return {.pull = pull_from(before, now, map)};
    }
    hand.seconds += seconds;
    if (distance(hand.start, now) > kStillMetres) {
        hand.is_pulling = true;
    } else if (hand.seconds >= kLongSeconds) {
        hand.is_spent = true;
        return {.long_pinch = hand.spot};
    }
    return {};
}

MapGrip::Change MapGrip::pull_with_two(const std::array<Pinch, 2>& now, const RoundTarget& map) {
    /// Hands closer than this would zoom wildly.
    constexpr float kClosest = 0.05F;
    auto& [first, second] = hands_;
    const auto before = std::array{first->now, second->now};
    for (std::size_t i = 0; i < now.size(); ++i) {
        hands_[i]->now = now[i];
        // Whichever hand stays goes on pulling, and no longer asks anything.
        hands_[i]->is_pulling = true;
        hands_[i]->is_spent = false;
    }
    return {.pull = pull_from(between(before[0], before[1]), between(now[0], now[1]), map),
            .zoom = std::max(distance(now[0], now[1]), kClosest) /
                    std::max(distance(before[0], before[1]), kClosest)};
}

}  // namespace vw::client
