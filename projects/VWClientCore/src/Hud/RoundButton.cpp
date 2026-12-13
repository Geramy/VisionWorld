#include <VWClientCore/Hud/RoundButton.hpp>

#include <VWClientCore/Options/HoldStill.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

/// About a degree and a half, for eyes that do not aim exactly and a head that turns meanwhile.
constexpr float kMarginMetres = 0.045F;
/// A hand that moves farther did not mean the button. Quick pinches of a headset moved 7 cm.
constexpr float kStillMetres = 0.08F;

/// How far from the rim someone looked, less than 0 within it. Empty when it was farther
/// than the margin.
std::optional<float> metres_beside(const RoundTarget& target, const Ray& ray) {
    const auto radius = std::hypot(target.up.x(), target.up.y(), target.up.z());
    const auto spot = target.hit(ray, kMarginMetres / radius);
    return spot ? std::optional{(std::hypot(spot->right, spot->up) - 1.0F) * radius} : std::nullopt;
}

bool is_meant(const RoundTarget& place, const Pinch& pinch, std::span<const RoundTarget> others) {
    if (pinch.area != 0 && place.area != 0) {
        // The player saw it light up.
        return pinch.area == place.area;
    }
    const auto beside = pinch.ray ? metres_beside(place, *pinch.ray) : std::nullopt;
    return beside && std::ranges::none_of(others, [&](const RoundTarget& other) {
        return metres_beside(other, *pinch.ray).value_or(kMarginMetres) < *beside;
    });
}

}  // namespace

RoundButton::Press RoundButton::update(PinchClaims& pinches, const std::optional<RoundTarget>& place,
                                       float seconds, std::span<const RoundTarget> others) {
    ignored_ = Ignored::No;
    if (!place && pinch_) {
        ignored_ = Ignored::ButtonWentAway;
        pinch_.reset();
    }
    if (!pinch_) {
        if (place) {
            look_for_new(pinches, *place, others);
        }
        skip_old(pinches.unclaimed());
        skip_old(pinches.claimed());
        return Press::None;
    }
    const auto& held = pinches.claimed();
    const auto is_it = [&](const auto& pinch) { return pinch && pinch->number == pinch_->number; };
    if (!is_it(held.walking) && !is_it(held.other)) {
        pinch_.reset();
        return Press::Quick;
    }
    // A frame that comes late must not make a pinch long.
    constexpr float kLongestFrame = 0.05F;
    held_seconds_ += std::min(seconds, kLongestFrame);
    const auto& now = is_it(held.walking) ? *held.walking : *held.other;
    const auto moved = std::hypot(now.x - pinch_->x, now.y - pinch_->y, now.z - pinch_->z);
    const bool walks = now.use == PinchUse::Moves && held_seconds_ >= kWalkersSeconds;
    if (moved > kStillMetres || walks) {
        if (now.use == PinchUse::Moves) {
            pinches.give_back(now.number);
        }
        pinch_.reset();
        ignored_ = walks ? Ignored::HandWalks : Ignored::HandMoved;
        return Press::None;
    }
    if (held_seconds_ >= HoldStill::kHoldSeconds) {
        pinch_.reset();
        return Press::Long;
    }
    return Press::None;
}

float RoundButton::progress() const {
    return pinch_ ? HoldStill::progress(held_seconds_) : 0.0F;
}

void RoundButton::look_for_new(PinchClaims& pinches, const RoundTarget& place,
                               std::span<const RoundTarget> others) {
    // A copy, as claiming changes what is unclaimed. Either hand may press it.
    const auto held = pinches.unclaimed();
    for (const auto& pinch : {held.walking, held.other}) {
        const bool is_new = pinch && pinch->number > newest_;
        if (is_new && !pinch_ && is_meant(place, *pinch, others)) {
            pinches.claim(pinch->number, "a round button");
            pinch_ = pinch;
            held_seconds_ = 0.0F;
        }
    }
}

void RoundButton::skip_old(const HeldPinches& held) {
    for (const auto& pinch : {held.walking, held.other}) {
        newest_ = std::max(newest_, pinch ? pinch->number : 0);
    }
}

}  // namespace vw::client
