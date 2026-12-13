#include <VWClientCore/Things/ThingGrip.hpp>

#include <VWShared/Things/Footprint.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace vw::client {
namespace {

using avatar::Vector3;
using things::ThingPlace;

/// The same thing, so far from where it was, but not over the edge of the city.
void move_by(things::Thing& thing, const Vector3& metres) {
    const auto bounds = things::Footprint::of(thing.form, thing.pose);
    const auto inside = [](float wanted, float low, float high) {
        return std::clamp(wanted, std::min(-low, 0.0F),
                          std::max(ThingPlace::kCityMetres - high, 0.0F));
    };
    const auto change = ThingPlace::at({inside(metres.x, bounds.low.x, bounds.high.x), metres.y,
                                        inside(metres.z, bounds.low.z, bounds.high.z)});
    thing.pose.place.x += change.x;
    thing.pose.place.y += change.y;
    thing.pose.place.z += change.z;
}

}  // namespace

ThingGrip::ThingGrip(GripWay way, const things::Thing& thing, const Vector3& to_thing)
    : way_(way),
      thing_(thing),
      gain_(std::clamp(std::hypot(to_thing.x, to_thing.y, to_thing.z) / kArmMetres, 1.0F,
                       kMostGain)) {
    const auto level = std::hypot(to_thing.x, to_thing.z);
    right_ = level > 0.0F ? Vector3{-to_thing.z / level, 0.0F, to_thing.x / level}
                          : Vector3{1.0F, 0.0F, 0.0F};
}

things::Thing ThingGrip::moved(const Vector3& hand) const {
    switch (way_) {
        case GripWay::Move:
            return placed(hand);
        case GripWay::Turn:
            return turned(hand);
        case GripWay::Size:
            return sized(hand);
    }
    return thing_;
}

things::Thing ThingGrip::placed(const Vector3& hand) const {
    auto thing = thing_;
    move_by(thing, hand * gain_);
    return thing;
}

things::Thing ThingGrip::turned(const Vector3& hand) const {
    // Its near side goes with the hand.
    const auto to_the_right = hand.x * right_.x + hand.z * right_.z;
    const auto angle = 2.0F * std::numbers::pi_v<float> * to_the_right / kMetresForATurn;
    auto thing = thing_;
    const auto turn = things::ThingTurn::about_up(angle).rotation();
    thing.pose.turn = things::ThingTurn::of(turn * thing.pose.turn.rotation());
    move_by(thing, {});
    return thing;
}

things::Thing ThingGrip::sized(const Vector3& hand) const {
    const auto& before = thing_.form.size;
    const auto [smallest, largest] = std::minmax({before.x, before.y, before.z});
    // All sides change alike, so it ends when one of them can go no further.
    const auto factor = std::clamp(std::exp2(hand.y / kMetresForDouble),
                                   static_cast<float>(things::ThingSize::kSmallest) /
                                       static_cast<float>(smallest),
                                   static_cast<float>(things::ThingSize::kLargest) /
                                       static_cast<float>(largest));
    const auto side = [&](std::int32_t length) {
        return static_cast<std::int32_t>(std::lround(static_cast<float>(length) * factor));
    };
    auto thing = thing_;
    thing.form.size =
        things::fitted(thing.form.shape, {side(before.x), side(before.y), side(before.z)});
    // It stays on what it stands on.
    const auto low = [](const things::Thing& one) {
        return things::Footprint::of(one.form, one.pose).low.y;
    };
    move_by(thing, {0.0F, low(thing_) - low(thing), 0.0F});
    return thing;
}

}  // namespace vw::client
