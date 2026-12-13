#include <VWClientCore/Body/Posture.hpp>

#include <array>
#include <utility>

namespace vw::client {

using namespace body;
using avatar::Bone;

namespace {

constexpr float kComeSeconds = 0.4F;
constexpr float kGoSeconds = 0.6F;

/// Of a bow the hips do this much and the back the rest, the same at each joint.
constexpr float kHipsShare = 0.4F;
/// Who leans forwards puts the hips back by this much of it, not to fall.
constexpr float kBalance = 0.18F;
/// The hips of someone who crouches stay this high, in leg lengths.
constexpr float kLowestHips = 0.32F;
constexpr float kNeckShare = 0.45F;
/// How far the shoulders turn for a hand that is a metre in front of the other.
constexpr float kShouldersPerMetre = 0.7F;
constexpr float kMostShoulders = degrees(24.0F);
constexpr float kHeadTakesShoulders = 0.2F;

constexpr std::array kBack{Bone::Spine, Bone::Chest, Bone::UpperChest};

/// How far the hips come down for a head that is too low. Nobody stands quite upright all the
/// time, and bent knees would show much more than a head that is a little too high.
float knees_for(float metres_down) {
    constexpr float kUnseen = 0.04F;
    return metres_down <= 0.0F ? 0.0F : metres_down * metres_down / (metres_down + kUnseen);
}

/// About which way something faces.
float yaw_of(const Rotation& turn) {
    const auto ahead = turn.turn({0.0F, 0.0F, 1.0F});
    return std::atan2(ahead.x, ahead.z);
}

/// How the bone between the shoulders is turned.
Rotation chest_of(const avatar::BodyPose& pose, const Rotation& hips) {
    auto turn = hips;
    for (const auto bone : kBack) {
        turn = turn * pose.rotation(bone);
    }
    return unit(turn);
}

/// Arms hang straight down, however the chest is turned from `before` to `now`.
void let_arms_hang(avatar::BodyPose& pose, const Rotation& before, const Rotation& now) {
    constexpr std::array kArms{std::pair{Bone::LeftShoulder, Bone::LeftUpperArm},
                               std::pair{Bone::RightShoulder, Bone::RightUpperArm}};
    for (const auto& [shoulder, arm] : kArms) {
        const auto& at_chest = pose.rotation(shoulder);
        pose.turn(arm, unit((now * at_chest).inverse() * before * at_chest * pose.rotation(arm)));
    }
}

}  // namespace

Posture::Posture(const BodyShape& shape)
    : shape_(shape),
      to_eyes_((shape.place(Bone::LeftEye) + shape.place(Bone::RightEye)) * 0.5F - shape.place(Bone::Head)) {}

void Posture::advance(const avatar::TrackedBody* body, float seconds) {
    if (body == nullptr) {
        share_ = std::max(share_ - seconds / kGoSeconds, 0.0F);
        return;
    }
    share_ = std::min(share_ + seconds / kComeSeconds, 1.0F);
    eyes_ = body->eyes;
    head_ = body->head;
}

float Posture::shoulders_turned(const HeldHand& left, const HeldHand& right) const {
    const auto ahead = [this](const HeldHand& hand) {
        constexpr float kHanging = 0.05F;
        return std::lerp(kHanging, hand.hand().wrist.z - eyes_.z, hand.share());
    };
    const auto hands = std::clamp((ahead(right) - ahead(left)) * kShouldersPerMetre, -kMostShoulders, kMostShoulders);
    return hands + yaw_of(head_) * kHeadTakesShoulders;
}

void Posture::write_to(avatar::BodyPose& pose, Hips& hips, const HeldHand& left, const HeldHand& right) const {
    const auto share = this->share();
    if (share <= 0.0F) {
        return;
    }
    const auto chest_before = chest_of(pose, hips.turn);
    const auto head_at = eyes_ - head_.turn(to_eyes_);
    const auto rest = shape_.between(Bone::Hips, Bone::Head);
    const auto upright = hips.place + rest;

    auto place = hips.place;
    place.x -= (head_at.x - upright.x) * kBalance;
    place.z -= (head_at.z - upright.z) * kBalance;
    const auto aside = std::hypot(head_at.x - place.x, head_at.z - place.z);
    const auto back = length(rest);
    const auto above = std::sqrt(std::max(back * back - aside * aside, 0.1F * back * back));
    const auto lowest = kLowestHips * shape_.leg_length();
    place.y = std::clamp(head_at.y - above, lowest, hips.place.y);

    const auto bow = turn_between(rest, head_at - place);
    const auto turned = shoulders_turned(left, right);
    const Rotation none{};
    const auto hips_turn = unit(mix(none, bow, kHipsShare) * hips.turn);
    const auto each = mix(none, bow, (1.0F - kHipsShare) / 3.0F) * about_y(turned / 3.0F);
    auto turn = hips_turn;
    auto at = place;
    auto last = Bone::Hips;
    for (const auto bone : kBack) {
        at = at + turn.turn(shape_.between(last, bone));
        const auto bent = unit(each * pose.rotation(bone));
        turn = unit(turn * bent);
        pose.turn(bone, mix(pose.rotation(bone), bent, share));
        last = bone;
    }
    const auto against_chest = unit(turn.inverse() * head_);
    const auto neck = mix(none, against_chest, kNeckShare);
    at = at + turn.turn(shape_.between(last, Bone::Neck));
    at = at + (turn * neck).turn(shape_.between(Bone::Neck, Bone::Head));
    pose.turn(Bone::Neck, mix(pose.rotation(Bone::Neck), neck, share));
    pose.turn(Bone::Head, mix(pose.rotation(Bone::Head), unit(neck.inverse() * against_chest), share));

    // A bent back is a little shorter than was assumed. The hips make up for it.
    const auto highest = hips.place.y;
    place = place + head_at - at;
    place.y = std::max(highest - knees_for(highest - place.y), lowest);
    hips.place = mix(hips.place, place, share);
    hips.turn = mix(hips.turn, hips_turn, share);
    let_arms_hang(pose, chest_before, chest_of(pose, hips.turn));
}

}  // namespace vw::client
