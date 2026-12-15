#include <VWClientCore/Map/LargeMap.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>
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

bool is_on_mark(const RoundTarget::Spot& spot, const MapPoint& mark) {
    constexpr auto kReach = 1.5F * LargeMap::kClosingSize;
    return std::hypot(spot.right - mark.right, spot.up - mark.up) < kReach;
}

}  // namespace

void LargeMap::update(PinchClaims& pinches, float seconds, const std::optional<HeadPose>& follows) {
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
    if (follows) {
        const auto& hands = pinches.claimed();
        follow(*follows, hands.walking || hands.other || beside_, seconds);
    }
}

void LargeMap::hang_before(const HeadPose& head) {
    before_ = head;
    target_ = in_front_of(head);
}

void LargeMap::follow(const HeadPose& head, bool is_in_use, float seconds) {
    constexpr float kGlideSeconds = 0.5F;
    if (!glide_) {
        if (keeper_.update(target_.centre, head, is_in_use, seconds)) {
            glide_ = Glide{.to = head};
        }
        return;
    }
    if (is_in_use) {
        glide_.reset();
        return;
    }
    const auto left_before = kGlideSeconds - glide_->seconds;
    glide_->seconds = std::min(glide_->seconds + seconds, kGlideSeconds);
    // How much of the rest of the way it goes now, so that it starts and ends softly.
    const auto softly = [](float share) { return share * share * (3 - 2 * share); };
    const auto still_to_go = [&](float left) { return softly(left / kGlideSeconds); };
    const auto step = 1 - still_to_go(kGlideSeconds - glide_->seconds) / still_to_go(left_before);
    const auto& to = glide_->to;
    const auto turn = std::remainder(to.yaw - before_.yaw, 2 * std::numbers::pi_v<float>);
    hang_before({.x = std::lerp(before_.x, to.x, step),
                 .y = std::lerp(before_.y, to.y, step),
                 .z = std::lerp(before_.z, to.z, step),
                 .yaw = before_.yaw + turn * step});
    if (glide_->seconds >= kGlideSeconds) {
        glide_.reset();
    }
}

std::optional<MapPoint> LargeMap::take_held_spot() {
    return std::exchange(held_spot_, std::nullopt);
}

void LargeMap::open(const HeadPose& head, const wire::WorldPosition& here) {
    view_.emplace(here);
    hang_before(head);
    keeper_.open();
    glide_.reset();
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
    if (near && is_on_mark(*near, kClosingMark)) {
        pinches.claim(pinch.number, "the large map");
        close();
        return;
    }
    if (near && is_on_mark(*near, kZoomInMark)) {
        pinches.claim(pinch.number, "the large map");
        view_->zoom(kButtonZoomFactor);
        return;
    }
    if (near && is_on_mark(*near, kZoomOutMark)) {
        pinches.claim(pinch.number, "the large map");
        view_->zoom(1.0F / kButtonZoomFactor);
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
