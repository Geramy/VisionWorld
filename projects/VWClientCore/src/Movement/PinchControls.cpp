#include <VWClientCore/Movement/PinchControls.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace vw::client {
namespace {

constexpr auto kPi = std::numbers::pi_v<float>;

struct Offset {
    float x;
    float z;
};

Offset turned(const Offset& offset, float yaw) {
    const auto c = std::cos(yaw);
    const auto s = std::sin(yaw);
    return {offset.x * c + offset.z * s, offset.z * c - offset.x * s};
}

/// Where something fixed to the head goes when the head moves.
Offset moved_with_head(const Offset& place, const PlayerStance& from, const PlayerStance& to,
                       float turn) {
    const auto around = turned({place.x - from.x, place.z - from.z}, turn);
    return {around.x + to.x, around.z + to.z};
}

/// Makes it easy to push straight ahead or back, and leaves straight sideways as it
/// is. `angle` is from straight ahead.
float straightened(float angle) {
    constexpr auto kStraight = PinchControls::kStraightDegrees * kPi / 180.0F;
    constexpr auto kSideways = kPi / 2;
    const auto from_sideways = std::abs(angle) - kSideways;
    const auto stretched = std::clamp(from_sideways * kSideways / (kSideways - kStraight), -kSideways,
                                      kSideways);
    return std::copysign(kSideways + stretched, angle);
}

}  // namespace

WalkInput PinchControls::read(const std::optional<Pinch>& pinch, const PlayerStance& head,
                              float seconds) {
    if (!pinch) {
        return {};
    }
    silent_seconds_ += seconds;
    if (hand_.number != pinch->number) {
        grab(*pinch, head);
    } else if (hand_.x != pinch->x || hand_.z != pinch->z) {
        carry_stick(*pinch, head);
    }
    const auto pushed = turned({pinch->x - stick_.x, pinch->z - stick_.z}, -stick_.yaw);
    follow({pushed.x, -pushed.z}, seconds);

    const auto length = std::hypot(push_.right, push_.forward);
    if (length <= kStillMetres) {
        return {};
    }
    const auto share = std::min((length - kStillMetres) / (kFullPushMetres - kStillMetres), 1.0F);
    const auto run = std::clamp((length - kRunFromMetres) / (kFullRunMetres - kRunFromMetres), 0.0F, 1.0F);
    const auto angle = straightened(std::atan2(push_.right, push_.forward));
    return {.right = std::sin(angle) * share, .forward = std::cos(angle) * share, .run = run};
}

void PinchControls::grab(const Pinch& pinch, const PlayerStance& head) {
    *this = {};
    hand_ = pinch;
    head_ = head;
    stick_ = {pinch.x, pinch.z, head.yaw};
}

/// Only the head is tracked, not the body. When the body turns or leans, the hand
/// comes along with the head, and that is not a push. When only the head turns, the
/// hand stays, and so does the stick.
void PinchControls::carry_stick(const Pinch& pinch, const PlayerStance& head) {
    // Long enough to tell moving along from trembling.
    constexpr float kRecentSeconds = 0.3F;
    constexpr float kTiny = 4e-6F;
    // A hand that hardly follows the head does not follow it, and one that nearly
    // does, does. Otherwise trembling adds up to a drift.
    constexpr float kUnsure = 0.3F;

    const auto turn = std::remainder(head.yaw - head_.yaw, 2 * kPi);
    const auto along = moved_with_head({hand_.x, hand_.z}, head_, head, turn);
    const Offset with_head{along.x - hand_.x, along.z - hand_.z};
    const auto kept = std::exp(-silent_seconds_ / kRecentSeconds);
    along_head_ = along_head_ * kept + (pinch.x - hand_.x) * with_head.x +
                  (pinch.z - hand_.z) * with_head.z;
    with_head_ = with_head_ * kept + with_head.x * with_head.x + with_head.z * with_head.z;
    const auto share = std::clamp(
        (along_head_ / (with_head_ + kTiny) - kUnsure) / (1.0F - 2.0F * kUnsure), 0.0F, 1.0F);

    const PlayerStance part_way{std::lerp(head_.x, head.x, share),
                                std::lerp(head_.z, head.z, share), 0.0F};
    const auto place = moved_with_head({stick_.x, stick_.z}, head_, part_way, turn * share);
    stick_ = {place.x, place.z, stick_.yaw + turn * share};
    hand_ = pinch;
    head_ = head;
    silent_seconds_ = 0.0F;
}

/// Goes after the hand at once when it leaves the circle in which it trembles, and
/// only slowly within.
void PinchControls::follow(const Push& push, float seconds) {
    constexpr float kSmoothSeconds = 0.08F;
    constexpr float kSettleSeconds = 1.0F;
    const auto passed = 1.0F - std::exp(-seconds / kSmoothSeconds);
    smooth_ = {std::lerp(smooth_.right, push.right, passed),
               std::lerp(smooth_.forward, push.forward, passed)};
    const Push rest{smooth_.right - push_.right, smooth_.forward - push_.forward};
    const auto length = std::hypot(rest.right, rest.forward);
    const auto outside = length > kTrembleMetres ? 1.0F - kTrembleMetres / length : 0.0F;
    const auto share = std::max(outside, 1.0F - std::exp(-seconds / kSettleSeconds));
    push_ = {push_.right + rest.right * share, push_.forward + rest.forward * share};
}

}  // namespace vw::client
