#include <VWClientCore/Map/LargeMap.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace vw::client {
namespace {

/// Eyes do not aim exactly. In radii.
constexpr float kMargin = 0.02F;

RoundTarget in_front_of(const HeadPose& head) {
    constexpr auto kRadius = LargeMap::kRadiusMetres;
    const auto cosine = std::cos(head.yaw);
    const auto sine = std::sin(head.yaw);
    // It leans back, so that it faces the eyes above its middle.
    const auto away = std::hypot(LargeMap::kMetresAway, LargeMap::kBelowEyesMetres);
    const auto upright = LargeMap::kMetresAway / away;
    const auto leaning = LargeMap::kBelowEyesMetres / away;
    return {.centre = {head.x - sine * LargeMap::kMetresAway, head.y - LargeMap::kBelowEyesMetres,
                       head.z - cosine * LargeMap::kMetresAway},
            .right = {cosine * kRadius, 0, -sine * kRadius},
            .up = {-sine * leaning * kRadius, upright * kRadius, -cosine * leaning * kRadius}};
}

bool is_on_closing_mark(const RoundTarget::Spot& spot) {
    constexpr auto kReach = 1.5F * LargeMap::kClosingSize;
    return std::hypot(spot.right - LargeMap::kClosingMark.right,
                      spot.up - LargeMap::kClosingMark.up) < kReach;
}

}  // namespace

void LargeMap::update(PinchClaims& pinches, float seconds) {
    held_spot_.reset();
    watch_beside(pinches.unclaimed(), seconds);
    auto newest = newest_;
    const auto held = pinches.unclaimed();
    for (const auto& pinch : {held.walking, held.other}) {
        if (pinch && pinch->number > newest_) {
            newest = std::max(newest, pinch->number);
            begin(*pinch, pinches);
        }
    }
    newest_ = newest;
    if (!view_) {
        return;
    }
    const auto change = grip_.update(pinches.claimed(), target_, seconds);
    view_->pull(change.pull);
    view_->zoom(change.zoom);
    held_spot_ = change.long_pinch;
}

std::optional<MapPoint> LargeMap::take_held_spot() {
    return std::exchange(held_spot_, std::nullopt);
}

void LargeMap::open(const HeadPose& head, const wire::WorldPosition& here) {
    view_.emplace(here);
    target_ = in_front_of(head);
    grip_ = {};
    beside_.reset();
}

void LargeMap::begin(const Pinch& pinch, PinchClaims& pinches) {
    if (!view_ || !pinch.ray) {
        return;
    }
    if (const auto spot = target_.hit(*pinch.ray, kMargin)) {
        pinches.claim(pinch.number, "the large map");
        grip_.grab(pinch, *spot);
        return;
    }
    if (pinch.use == PinchUse::Moves) {
        // They walk while the map is open.
        return;
    }
    const auto near = target_.hit(*pinch.ray, 1.0F);
    if (near && is_on_closing_mark(*near)) {
        pinches.claim(pinch.number, "the large map");
        close();
        return;
    }
    beside_ = Beside{.start = pinch};
}

void LargeMap::watch_beside(const HeldPinches& held, float seconds) {
    constexpr float kShortSeconds = 0.35F;
    if (!beside_) {
        return;
    }
    for (const auto& pinch : {held.walking, held.other}) {
        if (pinch && pinch->number == beside_->start.number) {
            beside_->seconds += seconds;
            beside_->has_moved |=
                std::hypot(pinch->x - beside_->start.x, pinch->y - beside_->start.y,
                           pinch->z - beside_->start.z) > MapGrip::kStillMetres;
            return;
        }
    }
    if (beside_->seconds <= kShortSeconds && !beside_->has_moved) {
        close();
    }
    beside_.reset();
}

}  // namespace vw::client
