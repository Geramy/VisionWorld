#include <VWClientCore/Loose/ThingPath.hpp>

#include <VWPhysics/Core/Moving.hpp>
#include <VWPhysics/World/Settings.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

using physics::Real3;
using physics::Turn;
using Moment = ThingPath::Moment;

constexpr double kTick = 1.0 / physics::Settings::kStepsPerSecond;

/// Turned on by any angle, also several times around.
[[nodiscard]] Turn turned(const Turn& turn, const Real3& spin, double seconds) {
    const auto speed = static_cast<double>(spin.length());
    if (speed < 1.0e-4) {
        return turn;
    }
    const auto half = 0.5 * speed * seconds;
    const auto part = static_cast<float>(std::sin(half) / speed);
    return (Turn{spin.x * part, spin.y * part, spin.z * part, static_cast<float>(std::cos(half))} *
            turn)
        .normalized();
}

/// From one turn to another by the shorter way. They are nearly the same.
[[nodiscard]] Turn between(const Turn& a, const Turn& b, float share) {
    const auto alike = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
    const auto other = alike < 0.0F ? -share : share;
    const auto own = 1.0F - share;
    return Turn{a.x * own + b.x * other, a.y * own + b.y * other, a.z * own + b.z * other,
                a.w * own + b.w * other}
        .normalized();
}

[[nodiscard]] Moment gone_on(const Moment& from, double seconds) {
    auto moment = from;
    moment.at += seconds;
    moment.place = physics::moved_on(from.place, from.speed * static_cast<float>(seconds));
    moment.turn = turned(from.turn, from.spin, seconds);
    return moment;
}

/// The only curve of the third degree with both places and both speeds. For whatever flies
/// freely it is the true one.
[[nodiscard]] Moment in_the_middle(const Moment& a, const Moment& b, double at) {
    const auto seconds = b.at - a.at;
    const auto t = (at - a.at) / seconds;
    const auto way = b.place - a.place;
    const auto first = a.speed.wide() * seconds;
    const auto last = b.speed.wide() * seconds;
    const auto t2 = t * t;
    const auto t3 = t2 * t;
    const auto passed = first * (t3 - 2.0 * t2 + t) + way * (3.0 * t2 - 2.0 * t3) + last * (t3 - t2);
    const auto change =
        first * (3.0 * t2 - 4.0 * t + 1.0) + way * (6.0 * t - 6.0 * t2) + last * (3.0 * t2 - 2.0 * t);
    const auto share = static_cast<float>(3.0 * t2 - 2.0 * t3);

    Moment moment;
    moment.at = at;
    moment.place = globe::Place::at(a.place.from_centre() + passed);
    moment.turn = between(turned(a.turn, a.spin, at - a.at), turned(b.turn, b.spin, at - b.at), share);
    moment.speed = Real3::from(change * (1.0 / seconds));
    moment.spin = a.spin * (1.0F - share) + b.spin * share;
    moment.is_at_rest = a.is_at_rest && b.is_at_rest;
    return moment;
}

}  // namespace

bool ThingPath::add(const Moment& moment) {
    const auto place = std::ranges::lower_bound(moments_, moment.at, {}, &Moment::at);
    if (place != moments_.end() && place->at - moment.at < 0.5 * kTick) {
        // That it rests is told exactly, and perhaps after the quick word about the same tick.
        const bool is_better = moment.is_at_rest && !place->is_at_rest;
        if (is_better) {
            *place = moment;
        }
        return is_better;
    }
    // What lay still was not spoken of, so it lay still until just before.
    const bool wakes = place != moments_.begin() && std::prev(place)->is_at_rest &&
                       moment.at - std::prev(place)->at > 1.5 * kTick;
    if (wakes) {
        auto still = *std::prev(place);
        still.at = moment.at - kTick;
        moments_.insert(moments_.insert(place, moment), still);
    } else {
        moments_.insert(place, moment);
    }
    if (moments_.size() > kMostMoments) {
        moments_.erase(moments_.begin());
    }
    return true;
}

void ThingPath::forget_before(double at) {
    const auto after = std::ranges::upper_bound(moments_, at, {}, &Moment::at);
    if (after - moments_.begin() > 2) {
        moments_.erase(moments_.begin(), after - 2);
    }
}

double ThingPath::newest_gap() const {
    return moments_.size() < 2 ? 0.0 : moments_.back().at - moments_[moments_.size() - 2].at;
}

ThingPath::Moment ThingPath::moment_at(double at) const {
    const auto after = std::ranges::upper_bound(moments_, at, {}, &Moment::at);
    if (after == moments_.begin()) {
        return moments_.front();
    }
    const auto& before = *std::prev(after);
    if (after != moments_.end()) {
        return in_the_middle(before, *after, at);
    }
    return before.is_at_rest ? before : gone_on(before, std::min(at - before.at, kGuessSeconds));
}

}  // namespace vw::client
