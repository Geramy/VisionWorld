#include <VWClientCore/World/PoseStream.hpp>

#include <VWClientCore/Body/BodyMath.hpp>
#include <VWClientCore/Body/HeldHand.hpp>

#include <algorithm>

namespace vw::client {
namespace {

constexpr std::size_t kMostKept = 12;
/// Whoever keeps still says so twice a second.
constexpr double kForgetSeconds = 2.0;
/// The shortest time to get from where they were held, as news was missing, to what came late.
constexpr double kCatchUpSeconds = 0.06;
/// After a longer pause they had kept still, which says nothing about how often news comes.
constexpr double kLongestGap = 0.35;

std::optional<avatar::TrackedHand> mix_hands(const std::optional<avatar::TrackedHand>& a,
                                             const std::optional<avatar::TrackedHand>& b, float share) {
    // A hand that comes or goes does so at once. HeldHand makes that soft.
    return a && b ? std::optional{HeldHand::mix(*a, *b, share)} : share < 0.5F ? a : b;
}

}  // namespace

avatar::TrackedBody PoseStream::mix(const avatar::TrackedBody& a, const avatar::TrackedBody& b, float share) {
    return {.yaw = a.yaw + body::shortest_turn(a.yaw, b.yaw) * share,
            .eyes = body::mix(a.eyes, b.eyes, share),
            .head = body::mix(a.head, b.head, share),
            .left = mix_hands(a.left, b.left, share),
            .right = mix_hands(a.right, b.right, share)};
}

void PoseStream::hear(double at, const avatar::TrackedBody& body, double now) {
    // A clock that stands still, goes back or runs ahead.
    if (!told_.empty() && (at <= newest_ || at > now + kForgetSeconds)) {
        return;
    }
    if (told_.empty()) {
        play_out_.start(now);
    } else {
        play_out_.learn(at, std::min(at - newest_, kLongestGap), now);
    }
    newest_ = at;
    const auto shown_at = play_out_.shown_at();
    if (body_ && !told_.empty() && told_.back().at < shown_at) {
        told_.push_back({shown_at, *body_});
        told_.push_back({std::max(at, shown_at + kCatchUpSeconds), body});
    } else if (told_.empty() || at > told_.back().at) {
        told_.push_back({at, body});
    } else {
        told_.back().body = body;
    }
    while (told_.size() > kMostKept) {
        told_.pop_front();
    }
}

void PoseStream::advance(float seconds, double now) {
    if (told_.empty()) {
        return;
    }
    if (now - newest_ > kForgetSeconds) {
        *this = {};
        return;
    }
    play_out_.advance(seconds, now);
    body_ = body_at(play_out_.shown_at());
    while (told_.size() > 2 && told_[1].at < play_out_.shown_at()) {
        told_.pop_front();
    }
}

avatar::TrackedBody PoseStream::body_at(double moment) const {
    const auto later = std::ranges::upper_bound(told_, moment, {}, &Told::at);
    if (later == told_.begin()) {
        return told_.front().body;
    }
    if (later == told_.end()) {
        return told_.back().body;
    }
    const auto& before = *std::prev(later);
    return mix(before.body, later->body, static_cast<float>((moment - before.at) / (later->at - before.at)));
}

}  // namespace vw::client
