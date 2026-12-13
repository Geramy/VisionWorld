#include <VWClientCore/Menu/MenuBar.hpp>

#include <VWClientCore/Movement/Ray.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

using wire::Vec3;

/// The discs and the names below them.
constexpr float kOnBarRadians = 0.06F;

float dot(const Vec3& a, const Vec3& b) {
    return a.x() * b.x() + a.y() * b.y() + a.z() * b.z();
}

Vec3 cross(const Vec3& a, const Vec3& b) {
    return {a.y() * b.z() - a.z() * b.y(), a.z() * b.x() - a.x() * b.z(),
            a.x() * b.y() - a.y() * b.x()};
}

Vec3 one_long(const Vec3& v) {
    const auto length = std::max(std::sqrt(dot(v, v)), 1e-6F);
    return {v.x() / length, v.y() / length, v.z() / length};
}

float angle_between(const Vec3& a, const Vec3& b) {
    const auto across = cross(a, b);
    return std::atan2(std::sqrt(dot(across, across)), dot(a, b));
}

Vec3 way_to(const Vec3& eyes, const RoundTarget& thing) {
    return one_long({thing.centre.x() - eyes.x(), thing.centre.y() - eyes.y(),
                     thing.centre.z() - eyes.z()});
}

}  // namespace

std::optional<std::size_t> MenuBar::update(PinchClaims& pinches, const Seen& seen, float seconds) {
    places_.assign(seen.places.begin(), seen.places.end());
    if (!is_open_) {
        const auto end = std::min(places_.size(), 1 + pages_);
        for (std::size_t i = 1; i < end; ++i) {
            places_[i].reset();
        }
    }
    auto pressed = buttons_.update(pinches, places_, seen.beside, seconds);
    const auto pinched = look_for_new(pinches);
    if (pressed == std::size_t{0}) {
        is_open_ = !is_open_;
        seconds_left_ = kOpenSeconds;
        pressed.reset();
    } else if (pressed && *pressed <= pages_) {
        is_open_ = false;
    } else if (pressed || pinched == Pinched::OnIt || looks_at_it(seen.head)) {
        seconds_left_ = kOpenSeconds;
    } else {
        seconds_left_ -= seconds;
        is_open_ = is_open_ && seconds_left_ > 0.0F && pinched != Pinched::Beside;
    }
    progress_ = std::clamp(progress_ + (is_open_ ? seconds : -seconds) / kSlideSeconds, 0.0F, 1.0F);
    return pressed;
}

float MenuBar::out() const {
    return progress_ * progress_ * (3.0F - 2.0F * progress_);
}

auto MenuBar::look_for_new(const PinchClaims& pinches) -> Pinched {
    auto found = Pinched::No;
    auto newest = newest_;
    const auto look = [&](const std::optional<Pinch>& pinch, bool is_claimed) {
        if (!pinch || pinch->number <= newest_) {
            return;
        }
        newest = std::max(newest, pinch->number);
        const auto beside = pinch->ray ? radians_beside(*pinch->ray) : std::nullopt;
        if (is_claimed || (beside && *beside < kOnBarRadians)) {
            found = Pinched::OnIt;
        } else if (found == Pinched::No) {
            found = Pinched::Beside;
        }
    };
    look(pinches.claimed().walking, true);
    look(pinches.claimed().other, true);
    look(pinches.unclaimed().walking, false);
    look(pinches.unclaimed().other, false);
    newest_ = newest;
    return found;
}

bool MenuBar::looks_at_it(const HeadPose& head) const {
    const Ray ahead{{head.x, head.y, head.z},
                    {-std::sin(head.yaw) * std::cos(head.pitch), std::sin(head.pitch),
                     -std::cos(head.yaw) * std::cos(head.pitch)}};
    const auto beside = radians_beside(ahead);
    if (!beside) {
        return false;
    }
    const bool is_below = ahead.direction.y() < way_to(ahead.origin, *places_.front()).y();
    return *beside < (is_below ? kNearFromBelowRadians : kNearRadians);
}

std::optional<float> MenuBar::radians_beside(const Ray& way) const {
    if (places_.empty() || !places_.front()) {
        return std::nullopt;
    }
    const auto left = way_to(way.origin, *places_.front());
    auto right = left;
    auto widest = 0.0F;
    for (const auto& place : places_) {
        const auto there = place ? way_to(way.origin, *place) : left;
        if (const auto apart = angle_between(left, there); apart > widest) {
            widest = apart;
            right = there;
        }
    }
    const auto looked = one_long(way.direction);
    const auto to_an_end = std::min(angle_between(looked, left), angle_between(looked, right));
    if (widest < 1e-3F) {
        return to_an_end;
    }
    const auto across = one_long(cross(right, left));
    const auto is_between =
        dot(cross(left, looked), across) <= 0.0F && dot(cross(looked, right), across) <= 0.0F;
    const auto above = std::abs(std::asin(std::clamp(dot(looked, across), -1.0F, 1.0F)));
    return is_between ? std::min(above, to_an_end) : to_an_end;
}

}  // namespace vw::client
