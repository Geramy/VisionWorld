#include <VWClientCore/Body/ArmReach.hpp>

#include <VWClientCore/Body/BodyMath.hpp>

namespace vw::client {

using namespace body;
using avatar::Bone;
using Side = BodyShape::Side;

namespace {

/// Nearer than this to the shoulder the upper arm and the forearm would be in each other.
constexpr float kNearestWrist = 0.13F;
/// People have longer and shorter arms than their avatars.
constexpr float kMostStretch = 1.25F;
/// A shoulder hangs a little when nothing lifts it.
constexpr float kHanging = degrees(4.0F);
/// What counts for the elbow when it is hardly beside the arm, in metres.
constexpr float kUnclearElbow = 0.03F;

Vector3 mirrored_if(bool is_right, const Vector3& v) {
    return is_right ? mirrored(v) : v;
}
Rotation mirrored_if(bool is_right, const Rotation& r) {
    return is_right ? mirrored(r) : r;
}

Vector3 bone(const BodyShape& shape, Side side, Bone left_from, Bone left_to, Bone right_from, Bone right_to) {
    return side == Side::Left ? shape.between(left_from, left_to) : mirrored(shape.between(right_from, right_to));
}

/// How far it turns around x, from -half a turn to half a turn.
float turn_about_x(const Rotation& r) {
    return std::remainder(2.0F * std::atan2(r.x, r.w), kFullTurn);
}

}  // namespace

ArmReach::ArmReach(const BodyShape& shape, Side side)
    : side_(side),
      to_shoulder_(bone(shape, side, Bone::UpperChest, Bone::LeftShoulder, Bone::UpperChest, Bone::RightShoulder)),
      to_arm_(bone(shape, side, Bone::LeftShoulder, Bone::LeftUpperArm, Bone::RightShoulder,
                   Bone::RightUpperArm)),
      arm_(bone(shape, side, Bone::LeftUpperArm, Bone::LeftLowerArm, Bone::RightUpperArm, Bone::RightLowerArm),
           bone(shape, side, Bone::LeftLowerArm, Bone::LeftHand, Bone::RightLowerArm, Bone::RightHand),
           {0.0F, 0.0F, -1.0F}, kNearestWrist) {}

Rotation ArmReach::shoulder_for(const Vector3& way) const {
    const auto far = length(way) / arm_.longest();
    const auto direction = unit(way);
    const auto lift = degrees(28.0F) * smooth(-0.1F, 1.0F, direction.y) * smooth(0.3F, 0.9F, far);
    const auto forwards = smooth(0.6F, 1.05F, far) * direction.z * degrees(direction.z > 0.0F ? 22.0F : 12.0F);
    return about_y(-forwards) * about_z(lift - kHanging);
}

Vector3 ArmReach::elbow_for(const Vector3& way) {
    const auto direction = unit(way);
    const Vector3 low{0.35F, -1.0F, -0.35F};
    const Vector3 high{1.0F, -0.15F, 0.25F};
    auto elbow = mix(low, high, smooth(0.1F, 0.95F, direction.y));
    // A hand on the other side takes the elbow in front of the body.
    elbow.x += 0.5F * smooth(0.0F, 0.8F, -direction.x);
    const auto beside = elbow - direction * dot(elbow, direction);
    return beside * kUnclearElbow;
}

void ArmReach::write(const Chest& chest, const avatar::TrackedHand& hand, float share, avatar::BodyPose& pose) {
    const bool is_right = side_ == Side::Right;
    const auto chest_turn = mirrored_if(is_right, chest.turn);
    const auto shoulder_at = mirrored_if(is_right, chest.place) + chest_turn.turn(to_shoulder_);
    const auto wrist = mirrored_if(is_right, hand.wrist);
    const auto hand_turn = mirrored_if(is_right, hand.turn);

    const auto resting = shoulder_at + chest_turn.turn(to_arm_);
    const auto shoulder = shoulder_for(chest_turn.inverse().turn(wrist - resting));
    const auto arm_at = shoulder_at + (chest_turn * shoulder).turn(to_arm_);
    const auto way = wrist - arm_at;
    auto out = chest_turn.turn(elbow_for(chest_turn.inverse().turn(way)));
    if (hand.to_elbow != Vector3{}) {
        const auto elbow = way + mirrored_if(is_right, hand.to_elbow);
        out = out + elbow - unit(way) * dot(elbow, unit(way));
    }
    const auto stretch = std::clamp(length(way) / arm_.longest(), 1.0F, kMostStretch);
    const auto bend = arm_.bend(arm_at, wrist, out, stretch);
    const auto against_forearm = unit(bend.lower.inverse() * hand_turn);
    twist_ += shortest_turn(twist_, turn_about_x(against_forearm));
    // Nobody winds their arm up any further, so it was the other way round.
    twist_ = std::abs(twist_) > kPi * 1.2F ? std::remainder(twist_, kFullTurn) : twist_;

    const auto put = [&](Bone left, Bone right, const Rotation& turn) {
        const auto bone = is_right ? right : left;
        pose.turn(bone, mix(pose.rotation(bone), mirrored_if(is_right, turn), share));
    };
    put(Bone::LeftShoulder, Bone::RightShoulder, shoulder);
    put(Bone::LeftUpperArm, Bone::RightUpperArm, unit((chest_turn * shoulder).inverse() * bend.upper));
    put(Bone::LeftLowerArm, Bone::RightLowerArm, unit(bend.upper.inverse() * bend.lower));
    put(Bone::LeftLowerArmTwist, Bone::RightLowerArmTwist, about_x(twist_ * 0.5F));
    put(Bone::LeftHand, Bone::RightHand, against_forearm);
    const auto part = is_right ? avatar::BodyPart::RightArm : avatar::BodyPart::LeftArm;
    pose.stretch(part, std::lerp(1.0F, stretch, share));
}

}  // namespace vw::client
