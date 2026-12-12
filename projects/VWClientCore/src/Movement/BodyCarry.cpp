#include <VWClientCore/Movement/BodyCarry.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace vw::client {
namespace {

using Way = BodyCarry::Way;

float along(const Way& a, const Way& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Way scaled(const Way& way, float by) {
    return {way.x * by, way.y * by, way.z * by, way.turn * by};
}

Way sum(const Way& a, const Way& b) {
    return {a.x + b.x, a.y + b.y, a.z + b.z, a.turn + b.turn};
}

float ramp(float value, float from, float to) {
    return std::clamp((value - from) / (to - from), 0.0F, 1.0F);
}

}  // namespace

Way BodyCarry::update(const Pinch& hand, const Body& body, float seconds) {
    // A hand that comes along does so within this time.
    constexpr float kRecentSeconds = 0.3F;
    const auto kept = std::exp(-seconds / kRecentSeconds);
    const Way hand_step{hand.x - hand_.x, hand.y - hand_.y, hand.z - hand_.z};
    const auto body_step = with_body(body);
    hand_ = hand;
    body_ = body;
    const auto remember = [](Way& way, const Way& step, float share) {
        way = sum(scaled(way, share), step);
    };
    remember(hand_went_, hand_step, kept);
    remember(body_went_, body_step, kept);
    recent_metres_ = recent_metres_ * kept + std::sqrt(along(body_step, body_step));
    // Between going one way and back again there is nothing to tell by.
    sure_ = std::max(sureness(), sure_ * kept);
    // A hand that surely comes along may still be a little behind.
    const auto kept_left = std::lerp(kept, 1.0F, sure_);
    remember(hand_left_, hand_step, kept_left);
    remember(body_left_, body_step, kept_left);

    const auto same_way = along(hand_left_, body_left_);
    if (same_way <= 0.0F) {
        return {};
    }
    // All that the hand went, but no farther than the body.
    const auto squared = along(body_left_, body_left_);
    const auto of_hand = sure_ * std::min(squared / same_way, 1.0F);
    const auto of_body = sure_ * std::min(same_way / squared, 1.0F);
    auto carried = scaled(hand_left_, of_hand);
    carried.turn = body_left_.turn * of_body;
    hand_left_ = scaled(hand_left_, 1.0F - of_hand);
    body_left_ = scaled(body_left_, 1.0F - of_body);
    return carried;
}

Way BodyCarry::with_body(const Body& body) const {
    const auto turn = std::remainder(body.head.yaw - body_.head.yaw, 2 * std::numbers::pi_v<float>);
    const auto c = std::cos(turn);
    const auto s = std::sin(turn);
    const auto x = hand_.x - body_.head.x;
    const auto z = hand_.z - body_.head.z;
    return {x * c + z * s + body.head.x - hand_.x, body.neck_height - body_.neck_height,
            z * c - x * s + body.head.z - hand_.z, turn};
}

float BodyCarry::sureness() const {
    // Shorter ways are trembling.
    constexpr float kShortMetres = 0.008F;
    constexpr float kClearMetres = 0.016F;
    const auto hand = std::sqrt(along(hand_went_, hand_went_));
    const auto body = std::sqrt(along(body_went_, body_went_));
    if (std::min(hand, body) <= kShortMetres) {
        return 0.0F;
    }
    const auto same_way = along(hand_went_, body_went_) / (hand * body);
    return ramp(same_way, 0.7F, 0.9F) * ramp(std::min(hand, body), kShortMetres, kClearMetres);
}

}  // namespace vw::client
