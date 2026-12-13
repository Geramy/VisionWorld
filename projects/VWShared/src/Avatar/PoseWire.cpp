#include <VWShared/Avatar/PoseWire.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <numbers>

namespace vw::avatar {
namespace {

constexpr float kMillimetres = 1000.0F;
constexpr float kPerElbowMetre = 200.0F;
constexpr float kOne = 32767.0F;
constexpr float kHalfTurn = 32768.0F;
constexpr float kPi = std::numbers::pi_v<float>;
constexpr float kDegrees = 180.0F / kPi;
constexpr std::uint8_t kLeft = 1;
constexpr std::uint8_t kRight = 2;

float length(const Vector3& v) {
    return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

/// Also takes what is not a number.
template <typename Integer>
Integer round_to(float value) {
    constexpr auto kMost = static_cast<float>(std::numeric_limits<Integer>::max());
    return std::isfinite(value) ? static_cast<Integer>(std::lround(std::clamp(value, -kMost, kMost)))
                                : Integer{0};
}

wire::Millimetres write_place(const Vector3& place) {
    return {round_to<std::int16_t>(place.x * kMillimetres), round_to<std::int16_t>(place.y * kMillimetres),
            round_to<std::int16_t>(place.z * kMillimetres)};
}

Vector3 read_place(const wire::Millimetres& place) {
    return Vector3{static_cast<float>(place.x()), static_cast<float>(place.y()),
                   static_cast<float>(place.z())} *
           (1.0F / kMillimetres);
}

/// No further than `most` from the origin, and a little less for the rounding.
Vector3 within(const Vector3& way, float most) {
    const auto metres = length(way);
    constexpr float kRounding = 0.002F;
    return metres > most - kRounding ? way * ((most - kRounding) / metres) : way;
}

Vector3 eyes_within_limits(const Vector3& eyes) {
    const auto lean = within({eyes.x, 0.0F, eyes.z}, PoseWire::kMaxLeanMetres);
    return {lean.x, std::clamp(eyes.y, PoseWire::kMinEyeMetres + 0.001F, PoseWire::kMaxEyeMetres - 0.001F), lean.z};
}

wire::PackedRotation write_turn(const Rotation& turn) {
    return {round_to<std::int16_t>(turn.x * kOne), round_to<std::int16_t>(turn.y * kOne),
            round_to<std::int16_t>(turn.z * kOne), round_to<std::int16_t>(turn.w * kOne)};
}

/// Empty for what turns nothing, as it is no rotation.
std::optional<Rotation> read_turn(const wire::PackedRotation& turn) {
    const std::array parts{static_cast<float>(turn.x()) / kOne, static_cast<float>(turn.y()) / kOne,
                           static_cast<float>(turn.z()) / kOne, static_cast<float>(turn.w()) / kOne};
    const auto size = std::sqrt(parts[0] * parts[0] + parts[1] * parts[1] + parts[2] * parts[2] +
                                parts[3] * parts[3]);
    if (size < 0.98F || size > 1.02F) {
        return std::nullopt;
    }
    return Rotation{parts[0] / size, parts[1] / size, parts[2] / size, parts[3] / size};
}

wire::PoseHand write_hand(const TrackedHand& hand, const Vector3& eyes) {
    std::array<std::int8_t, TrackedHand::kFingerAngles> fingers{};
    std::ranges::transform(hand.fingers, fingers.begin(),
                           [](float angle) { return round_to<std::int8_t>(angle * kDegrees); });
    return {write_place(eyes + within(hand.wrist - eyes, PoseWire::kMaxReachMetres)),
            write_turn(hand.turn),
            round_to<std::int8_t>(hand.to_elbow.x * kPerElbowMetre),
            round_to<std::int8_t>(hand.to_elbow.y * kPerElbowMetre),
            round_to<std::int8_t>(hand.to_elbow.z * kPerElbowMetre),
            flatbuffers::span<const std::int8_t, TrackedHand::kFingerAngles>{fingers}};
}

std::optional<TrackedHand> read_hand(const wire::PoseHand& hand, const Vector3& eyes) {
    const auto turn = read_turn(hand.turn());
    const auto wrist = read_place(hand.wrist());
    if (!turn || length(wrist - eyes) > PoseWire::kMaxReachMetres) {
        return std::nullopt;
    }
    TrackedHand read{.wrist = wrist,
                     .turn = *turn,
                     .to_elbow = Vector3{static_cast<float>(hand.elbow_x()), static_cast<float>(hand.elbow_y()),
                                         static_cast<float>(hand.elbow_z())} *
                                 (1.0F / kPerElbowMetre)};
    for (std::size_t i = 0; i < read.fingers.size(); ++i) {
        read.fingers[i] = static_cast<float>(hand.fingers()->Get(static_cast<std::uint32_t>(i))) / kDegrees;
    }
    return read;
}

}  // namespace

wire::Pose PoseWire::write(std::uint32_t time_ms, const TrackedBody& body) {
    const auto yaw = std::isfinite(body.yaw) ? std::remainder(body.yaw, 2.0F * kPi) : 0.0F;
    const auto hands = (body.left ? kLeft : 0U) | (body.right ? kRight : 0U);
    const auto eyes = eyes_within_limits(body.eyes);
    return {time_ms,
            round_to<std::int16_t>(yaw / kPi * kHalfTurn),
            static_cast<std::uint8_t>(hands),
            write_place(eyes),
            write_turn(body.head),
            body.left ? write_hand(*body.left, eyes) : wire::PoseHand{},
            body.right ? write_hand(*body.right, eyes) : wire::PoseHand{}};
}

std::optional<TrackedBody> PoseWire::read(const wire::Pose& pose) {
    const auto head = read_turn(pose.head());
    const auto eyes = read_place(pose.eyes());
    if (!head || std::hypot(eyes.x, eyes.z) > kMaxLeanMetres || eyes.y < kMinEyeMetres ||
        eyes.y > kMaxEyeMetres || (pose.hands() & ~(kLeft | kRight)) != 0) {
        return std::nullopt;
    }
    TrackedBody body{.yaw = static_cast<float>(pose.yaw()) / kHalfTurn * kPi,
                     .eyes = eyes,
                     .head = *head,
                     .left = {},
                     .right = {}};
    if ((pose.hands() & kLeft) != 0 && !(body.left = read_hand(pose.left(), eyes))) {
        return std::nullopt;
    }
    if ((pose.hands() & kRight) != 0 && !(body.right = read_hand(pose.right(), eyes))) {
        return std::nullopt;
    }
    return body;
}

}  // namespace vw::avatar
