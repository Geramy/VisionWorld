#include <VWClientCore/World/PersonPath.hpp>

#include <VWClientCore/Body/BodyMath.hpp>

#include <algorithm>
#include <cmath>
#include <iterator>

namespace vw::client {
namespace {

using avatar::Vector3;
using body::length;

/// The server lets nobody go faster for long.
constexpr float kMaxMetresPerSecond = 60.0F;

/// Standing still is the better guess for someone who claims an absurd speed.
Vector3 believable(const Vector3& speed) {
    return length(speed) <= kMaxMetresPerSecond ? speed : Vector3{};
}

float shared_way(const PersonPath::Spot& from, const PersonPath::Spot& to, double at) {
    return std::clamp(static_cast<float>((at - from.at) / (to.at - from.at)), 0.0F, 1.0F);
}

/// Nobody gets this far on foot, whatever they said about their speed.
bool is_jump(const PersonPath::Spot& from, const PersonPath::Spot& to) {
    const auto seconds = static_cast<float>(to.at - from.at);
    const auto speed = std::max(length(from.velocity), length(to.velocity));
    return length(to.place - from.place) > 1.0F + (8.0F + 3.0F * speed) * seconds;
}

/// The server had no move from them since, so `later` is no news of where they are. The
/// difference stays correct when the counter wraps around.
bool is_repeated(const PersonPath::Spot& spot, const PersonPath::Spot& later) {
    const auto moves = static_cast<std::int32_t>(later.sequence - spot.sequence);
    return moves < 0 || (moves == 0 && length(later.place - spot.place) < 0.001F);
}

/// Seconds at full speed that bring somebody as far as `seconds` of guessing.
float guessed(double seconds) {
    const auto fading = std::clamp(seconds - PersonPath::kGuessSeconds, 0.0, PersonPath::kFadeSeconds);
    return static_cast<float>(std::min(seconds, PersonPath::kGuessSeconds) + fading -
                              fading * fading / (2.0 * PersonPath::kFadeSeconds));
}

}  // namespace

bool PersonPath::is_news(const Spot& spot) const {
    const auto next = std::ranges::lower_bound(spots_, spot.at, {}, &Spot::at);
    if (next != spots_.end() && (next->at == spot.at || is_jump(spot, *next))) {
        return false;
    }
    return next == spots_.begin() || !is_repeated(*std::prev(next), spot);
}

PersonPath::News PersonPath::add(const Spot& spot) {
    if (!is_news(spot)) {
        return News::Nothing;
    }
    const auto next = std::ranges::lower_bound(spots_, spot.at, {}, &Spot::at);
    const bool has_jumped = next != spots_.begin() && is_jump(*std::prev(next), spot);
    const auto added = spots_.insert(next, spot);
    added->velocity = believable(spot.velocity);
    if (has_jumped) {
        spots_.erase(spots_.begin(), added);
    } else if (spots_.size() > kMostSpots) {
        spots_.erase(spots_.begin());
    }
    speed_at_end_ = speed_at_end();
    return has_jumped ? News::Jumped : News::GoesOn;
}

void PersonPath::carry(const SceneMove& move) {
    for (auto& spot : spots_) {
        spot.place = move(spot.place);
    }
}

void PersonPath::forget_before(double at) {
    const auto index = after(at - kSmoothSeconds);
    if (index > 1) {
        spots_.erase(spots_.begin(), spots_.begin() + static_cast<std::ptrdiff_t>(index) - 1);
    }
}

bool PersonPath::is_at_end(const Vector3& place, float metres) const {
    return length(place - spots_.back().place) <= metres;
}

double PersonPath::newest_gap() const {
    return spots_.size() > 1 ? spots_.back().at - spots_[spots_.size() - 2].at : 0.0;
}

avatar::Vector3 PersonPath::place_at(double at) const {
    constexpr int kSamples = 8;
    Vector3 sum{};
    for (int i = 0; i < kSamples; ++i) {
        sum = sum + sharp_place_at(at + ((i + 0.5) / kSamples - 0.5) * kSmoothSeconds);
    }
    return sum * (1.0F / kSamples);
}

float PersonPath::yaw_at(double at) const {
    const auto index = after(at);
    if (index == 0 || index == spots_.size()) {
        return index == 0 ? spots_.front().yaw : spots_.back().yaw;
    }
    const auto& from = spots_[index - 1];
    const auto turn = body::shortest_turn(from.yaw, spots_[index].yaw);
    return from.yaw + turn * shared_way(from, spots_[index], at);
}

float PersonPath::scale_at(double at) const {
    const auto index = after(at);
    if (index == 0 || index == spots_.size()) {
        return index == 0 ? spots_.front().scale : spots_.back().scale;
    }
    const auto& from = spots_[index - 1];
    return std::lerp(from.scale, spots_[index].scale, shared_way(from, spots_[index], at));
}

std::size_t PersonPath::after(double at) const {
    const auto found = std::ranges::upper_bound(spots_, at, {}, &Spot::at);
    return static_cast<std::size_t>(found - spots_.begin());
}

/// Somebody new was already on their way, so before the first place it guesses as well.
avatar::Vector3 PersonPath::sharp_place_at(double at) const {
    const auto index = after(at);
    if (index == 0) {
        return spots_.front().place - spots_.front().velocity * guessed(spots_.front().at - at);
    }
    if (index == spots_.size()) {
        return spots_.back().place + speed_at_end_ * guessed(at - spots_.back().at);
    }
    const auto& from = spots_[index - 1];
    return body::mix(from.place, spots_[index].place, shared_way(from, spots_[index], at));
}

/// What they said themselves can be far off, as one step of theirs may be uneven.
avatar::Vector3 PersonPath::speed_at_end() const {
    const auto& last = spots_.back();
    const auto is_recent = [&last](const Spot& spot) { return last.at - spot.at <= kSmoothSeconds; };
    const auto first = std::ranges::find_if(spots_, is_recent);
    const auto seconds = static_cast<float>(last.at - first->at);
    return seconds > 0.0F ? believable((last.place - first->place) * (1.0F / seconds)) : last.velocity;
}

}  // namespace vw::client
