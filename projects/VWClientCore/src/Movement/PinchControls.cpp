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

WalkInput PinchControls::read(const HeldPinches& pinches, const PlayerStance& head) {
    WalkInput input;
    if (pinches.walking) {
        const auto metres = pull(walking_, *pinches.walking, head);
        const auto length = std::hypot(metres.right, metres.forward);
        if (length > kStillMetres) {
            const auto share =
                std::min((length - kStillMetres) / (kFullPushMetres - kStillMetres), 1.0F);
            const auto angle = straightened(std::atan2(metres.right, metres.forward));
            input.right = std::sin(angle) * share;
            input.forward = std::cos(angle) * share;
        }
    }
    if (turns_ && pinches.turning) {
        if (pinches.turning->number != turning_.hand.number) {
            turned_at_ = 0.0F;
        }
        const auto dragged = pull(turning_, *pinches.turning, head).right - turned_at_;
        input.turns_right = static_cast<int>(dragged / kMetresPerTurn);
        turned_at_ += static_cast<float>(input.turns_right) * kMetresPerTurn;
    }
    return input;
}

/// Only the head is tracked, not the body. When the body turns or leans, the hand
/// comes along with the head, and that is not a push. When only the head turns, the
/// hand stays, and so does the stick.
void PinchControls::carry(Grip& grip, const Pinch& pinch, const PlayerStance& head) {
    const auto& before = grip.hand;
    const auto turn = std::remainder(head.yaw - grip.head.yaw, 2 * kPi);
    const auto along = moved_with_head({before.x, before.z}, grip.head, head, turn);
    const Offset as_one{along.x - before.x, along.z - before.z};
    const auto size = as_one.x * as_one.x + as_one.z * as_one.z;
    if (size <= 0.0F) {
        return;
    }
    const auto share = std::clamp(
        ((pinch.x - before.x) * as_one.x + (pinch.z - before.z) * as_one.z) / size, 0.0F, 1.0F);
    const PlayerStance part_way{std::lerp(grip.head.x, head.x, share),
                                std::lerp(grip.head.z, head.z, share), 0.0F};
    const auto place =
        moved_with_head({grip.stick.x, grip.stick.z}, grip.head, part_way, turn * share);
    grip.stick = {place.x, place.z, grip.stick.yaw + turn * share};
}

WalkInput PinchControls::pull(Grip& grip, const Pinch& pinch, const PlayerStance& head) {
    if (grip.hand.number != pinch.number) {
        grip = {pinch, head, {pinch.x, pinch.z, head.yaw}};
    } else if (grip.hand.x != pinch.x || grip.hand.z != pinch.z) {
        carry(grip, pinch, head);
        grip.hand = pinch;
        grip.head = head;
    }
    const auto pushed = turned({pinch.x - grip.stick.x, pinch.z - grip.stick.z}, -grip.stick.yaw);
    return {.right = pushed.x, .forward = -pushed.z};
}

}  // namespace vw::client
