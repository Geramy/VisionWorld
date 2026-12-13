#include <VWClientCore/Body/ActedBody.hpp>

#include <VWClientCore/Body/BodyMath.hpp>
#include <VWClientCore/Body/HeldHand.hpp>

namespace vw::client {

using namespace body;
using avatar::TrackedHand;

namespace {

constexpr Vector3 kEyes{0.0F, 1.62F, 0.11F};
constexpr float kForearm = 0.26F;
/// How slowly a hand goes over to something else.
constexpr float kHandSeconds = 0.11F;
constexpr float kHeadSeconds = 0.25F;

/// A left hand whose fingers point along `fingers`, with its back towards `back`.
Rotation hand_turned(const Vector3& fingers, const Vector3& back) {
    const auto along = unit(fingers);
    const auto out = unit(back - along * dot(back, along));
    return turn_frame({1.0F, 0.0F, 0.0F}, {0.0F, 1.0F, 0.0F}, along, out);
}

void bend_fingers(TrackedHand& hand, std::size_t first, float angle) {
    for (auto finger = first; finger < 4; ++finger) {
        hand.fingers[4 * finger] = angle;
        hand.fingers[4 * finger + 2] = angle * 1.15F;
        hand.fingers[4 * finger + 3] = angle * 0.7F;
    }
}

TrackedHand wave(float seconds) {
    const Vector3 elbow{0.40F, 1.25F, 0.16F};
    const auto swing = degrees(22.0F) * std::sin(seconds * 7.5F);
    const Vector3 up{std::sin(swing + 0.15F), std::cos(swing + 0.15F), 0.12F};
    const auto wrist = elbow + unit(up) * kForearm;
    TrackedHand hand{.wrist = wrist, .turn = hand_turned(up, {0.0F, 0.0F, -1.0F}), .to_elbow = elbow - wrist};
    bend_fingers(hand, 0, degrees(6.0F));
    for (std::size_t finger = 0; finger < 4; ++finger) {
        hand.fingers[4 * finger + 1] = degrees(8.0F - 6.0F * static_cast<float>(finger));
    }
    return hand;
}

TrackedHand talk(float seconds, float offset) {
    const auto at = seconds * 2.1F + offset * 4.0F;
    const Vector3 wrist{0.21F + 0.05F * std::sin(at * 0.7F), 1.08F + 0.07F * std::sin(at * 1.3F),
                        0.33F + 0.06F * std::sin(at)};
    const Vector3 fingers{-0.25F + 0.2F * std::sin(at * 0.9F), 0.25F + 0.2F * std::sin(at * 1.3F), 1.0F};
    TrackedHand hand{.wrist = wrist, .turn = hand_turned(fingers, {0.8F, -0.35F, 0.0F}), .to_elbow = {}};
    bend_fingers(hand, 0, degrees(17.0F + 11.0F * std::sin(at * 1.1F)));
    return hand;
}

TrackedHand point(float seconds) {
    const Vector3 ahead{0.12F + 0.03F * std::sin(seconds), 0.12F, 1.0F};
    const Vector3 shoulder{0.17F, 1.38F, 0.03F};
    TrackedHand hand{.wrist = shoulder + unit(ahead) * 0.49F, .turn = hand_turned(ahead, {0.7F, 0.7F, 0.0F}), .to_elbow = {}};
    bend_fingers(hand, 1, degrees(78.0F));
    hand.fingers[TrackedHand::kThumb] = degrees(35.0F);
    hand.fingers[TrackedHand::kThumb + 1] = degrees(-18.0F);
    hand.fingers[TrackedHand::kThumb + 3] = degrees(-25.0F);
    return hand;
}

TrackedHand other_side(TrackedHand hand) {
    hand.wrist = mirrored(hand.wrist);
    hand.turn = mirrored(hand.turn);
    hand.to_elbow = mirrored(hand.to_elbow);
    return hand;
}

}  // namespace

ActedBody::ActedBody(std::uint64_t person)
    : person_(person), seconds_left_(4.0F * trait(person, 400)), moment_(30.0F * trait(person, 401)), eyes_(kEyes) {}

ActedBody::ActedBody(std::uint64_t person, Act act) : ActedBody(person) {
    act_ = act;
    is_fixed_ = true;
}

void ActedBody::choose(bool is_walking) {
    ++count_;
    const auto last = act_;
    const auto number = static_cast<std::size_t>(trait(person_, 410 + 2 * count_) * static_cast<float>(kActs));
    act_ = static_cast<Act>(std::min(number, kActs - 1));
    act_ = act_ == last || (is_walking && act_ == Act::Bow) ? Act::Rest : act_;
    seconds_left_ = 3.0F + 3.0F * trait(person_, 411 + 2 * count_);
    act_seconds_ = 0.0F;
}

std::optional<TrackedHand> ActedBody::wanted(bool is_left) const {
    const bool is_the_left_handed = trait(person_, 402) < 0.15F;
    const bool is_free = is_left == is_the_left_handed;
    switch (act_) {
        case Act::Wave:
            return is_free ? std::optional{wave(moment_)} : std::nullopt;
        case Act::Point:
            return is_free ? std::optional{point(moment_)} : std::nullopt;
        case Act::Talk:
            return talk(moment_, is_left ? 0.0F : 0.37F);
        case Act::Rest:
        case Act::LookRound:
        case Act::Bow:
            break;
    }
    return std::nullopt;
}

void ActedBody::follow(std::optional<TrackedHand>& hand, bool is_left, float seconds) const {
    auto goal = wanted(is_left);
    if (!goal) {
        hand.reset();
        return;
    }
    if (!is_left) {
        goal = other_side(*goal);
    }
    hand = hand ? HeldHand::mix(*hand, *goal, share_of_way(seconds, kHandSeconds)) : *goal;
}

void ActedBody::advance(float seconds, bool is_walking) {
    moment_ += seconds;
    act_seconds_ += seconds;
    seconds_left_ -= seconds;
    if (!is_fixed_ && seconds_left_ <= 0.0F) {
        choose(is_walking);
    }
    follow(left_, true, seconds);
    follow(right_, false, seconds);

    auto eyes = kEyes;
    auto head = about_y(degrees(7.0F) * std::sin(moment_ * 0.5F)) * about_x(degrees(3.0F) * std::sin(moment_ * 0.8F));
    if (act_ == Act::LookRound) {
        head = about_y(degrees(55.0F) * std::sin(act_seconds_ * 1.6F)) * about_x(degrees(8.0F) * std::sin(act_seconds_));
    } else if (act_ == Act::Bow) {
        const auto down = smooth(0.0F, 0.9F, act_seconds_) * (1.0F - smooth(1.7F, 2.7F, act_seconds_));
        eyes = eyes + Vector3{0.0F, -0.22F, 0.36F} * down;
        head = about_x(degrees(48.0F) * down);
    } else if (act_ == Act::Talk) {
        head = head * about_x(degrees(6.0F) * std::sin(moment_ * 3.1F));
    }
    const auto share = share_of_way(seconds, kHeadSeconds);
    eyes_ = mix(eyes_, eyes, share);
    head_ = mix(head_, head, share);
}

avatar::TrackedBody ActedBody::body(float yaw) const {
    return {.yaw = yaw, .eyes = eyes_, .head = head_, .left = left_, .right = right_};
}

}  // namespace vw::client
