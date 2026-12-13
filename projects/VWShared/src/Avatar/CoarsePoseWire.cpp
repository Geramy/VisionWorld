#include <VWShared/Avatar/CoarsePoseWire.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <numbers>

namespace vw::avatar {
namespace {

constexpr float kPi = std::numbers::pi_v<float>;
constexpr float kDegrees = 180.0F / kPi;
constexpr float kHalfTurn = 32768.0F;
constexpr float kOne = 127.0F;
constexpr float kPerWristMetre = 1000.0F / 12.0F;
constexpr float kPerElbowMetre = 200.0F;
constexpr float kPerEyeMetre = 100.0F;
constexpr unsigned kLeft = 1;
constexpr unsigned kRight = 2;
constexpr std::size_t kFingers = 5;

/// Also takes what is not a number.
template <typename Integer>
Integer round_to(float value) {
    constexpr auto kMost = static_cast<float>(std::numeric_limits<Integer>::max());
    constexpr auto kLeast = std::is_signed_v<Integer> ? -kMost : 0.0F;
    return std::isfinite(value) ? static_cast<Integer>(std::lround(std::clamp(value, kLeast, kMost))) : Integer{0};
}

std::optional<Rotation> turn_of(int x, int y, int z, int w) {
    const Rotation turn{static_cast<float>(x) / kOne, static_cast<float>(y) / kOne, static_cast<float>(z) / kOne,
                        static_cast<float>(w) / kOne};
    const auto size = std::sqrt(turn.x * turn.x + turn.y * turn.y + turn.z * turn.z + turn.w * turn.w);
    if (size < 0.95F || size > 1.05F) {
        return std::nullopt;
    }
    return Rotation{turn.x / size, turn.y / size, turn.z / size, turn.w / size};
}

Vector3 vector_of(int x, int y, int z, float per_metre) {
    return Vector3{static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)} * (1.0F / per_metre);
}

/// The joints of one finger that bend alike: the first, the third and the fourth angle of a
/// finger, and the first of each pair for the thumb. See TrackedHand.
std::array<std::size_t, 3> bends_of(std::size_t finger) {
    const auto first = finger * 4;
    return first < TrackedHand::kThumb ? std::array{first, first + 2, first + 3}
                                       : std::array{first, first + 2, first + 4};
}

wire::CoarseHand write_hand(const TrackedHand& hand, const Vector3& eyes) {
    std::array<std::int8_t, kFingers> bends{};
    for (std::size_t finger = 0; finger < kFingers; ++finger) {
        auto sum = 0.0F;
        for (const auto joint : bends_of(finger)) {
            sum += hand.fingers[joint];
        }
        bends[finger] = round_to<std::int8_t>(sum / 3.0F * kDegrees);
    }
    const auto way = hand.wrist - eyes;
    return {round_to<std::int8_t>(way.x * kPerWristMetre),
            round_to<std::int8_t>(way.y * kPerWristMetre),
            round_to<std::int8_t>(way.z * kPerWristMetre),
            round_to<std::int8_t>(hand.turn.x * kOne),
            round_to<std::int8_t>(hand.turn.y * kOne),
            round_to<std::int8_t>(hand.turn.z * kOne),
            round_to<std::int8_t>(hand.turn.w * kOne),
            round_to<std::int8_t>(hand.to_elbow.x * kPerElbowMetre),
            round_to<std::int8_t>(hand.to_elbow.y * kPerElbowMetre),
            round_to<std::int8_t>(hand.to_elbow.z * kPerElbowMetre),
            flatbuffers::span<const std::int8_t, kFingers>{bends}};
}

std::optional<TrackedHand> read_hand(const wire::CoarseHand& hand, const Vector3& eyes) {
    const auto turn = turn_of(hand.turn_x(), hand.turn_y(), hand.turn_z(), hand.turn_w());
    if (!turn) {
        return std::nullopt;
    }
    TrackedHand read{.wrist = eyes + vector_of(hand.wrist_x(), hand.wrist_y(), hand.wrist_z(), kPerWristMetre),
                     .turn = *turn,
                     .to_elbow = vector_of(hand.elbow_x(), hand.elbow_y(), hand.elbow_z(), kPerElbowMetre)};
    for (std::size_t finger = 0; finger < kFingers; ++finger) {
        for (const auto joint : bends_of(finger)) {
            read.fingers[joint] =
                static_cast<float>(hand.bends()->Get(static_cast<std::uint32_t>(finger))) / kDegrees;
        }
    }
    return read;
}

}  // namespace

wire::CoarsePose CoarsePoseWire::write(PlayerId player, std::uint32_t age, const TrackedBody& body) {
    const auto yaw = std::isfinite(body.yaw) ? std::remainder(body.yaw, 2.0F * kPi) : 0.0F;
    const auto hands = (body.left ? kLeft : 0U) | (body.right ? kRight : 0U) | (std::min(age, kMostAge) << 2U);
    const auto lean_x = round_to<std::int8_t>(body.eyes.x * kPerEyeMetre);
    const auto lean_z = round_to<std::int8_t>(body.eyes.z * kPerEyeMetre);
    const auto height = round_to<std::uint8_t>(body.eyes.y * kPerEyeMetre);
    const Vector3 sent{static_cast<float>(lean_x) / kPerEyeMetre, static_cast<float>(height) / kPerEyeMetre,
                       static_cast<float>(lean_z) / kPerEyeMetre};
    return {static_cast<std::uint64_t>(player),
            round_to<std::int16_t>(yaw / kPi * kHalfTurn),
            static_cast<std::uint8_t>(hands),
            lean_x,
            lean_z,
            height,
            round_to<std::int8_t>(body.head.x * kOne),
            round_to<std::int8_t>(body.head.y * kOne),
            round_to<std::int8_t>(body.head.z * kOne),
            round_to<std::int8_t>(body.head.w * kOne),
            body.left ? write_hand(*body.left, sent) : wire::CoarseHand{},
            body.right ? write_hand(*body.right, sent) : wire::CoarseHand{}};
}

std::optional<TrackedBody> CoarsePoseWire::read(const wire::CoarsePose& pose) {
    const auto head = turn_of(pose.head_x(), pose.head_y(), pose.head_z(), pose.head_w());
    if (!head) {
        return std::nullopt;
    }
    TrackedBody body{.yaw = static_cast<float>(pose.yaw()) / kHalfTurn * kPi,
                     .eyes = vector_of(pose.lean_x(), pose.height(), pose.lean_z(), kPerEyeMetre),
                     .head = *head,
                     .left = {},
                     .right = {}};
    if ((pose.hands() & kLeft) != 0 && !(body.left = read_hand(pose.left(), body.eyes))) {
        return std::nullopt;
    }
    if ((pose.hands() & kRight) != 0 && !(body.right = read_hand(pose.right(), body.eyes))) {
        return std::nullopt;
    }
    return body;
}

}  // namespace vw::avatar
