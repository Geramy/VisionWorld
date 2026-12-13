#include <VWClientCore/Body/UpperBody.hpp>

#include <VWClientCore/Body/BodyMath.hpp>
#include <VWClientCore/Body/FingerBends.hpp>

namespace vw::client {

using namespace body;
using avatar::Bone;
using avatar::BodyPart;
using avatar::Certainty;

UpperBody::UpperBody(const BodyShape& shape)
    : shape_(shape),
      size_(shape.eye_height() / avatar::Skeleton::kEyeHeightMetres),
      posture_(shape),
      left_arm_(shape, BodyShape::Side::Left),
      right_arm_(shape, BodyShape::Side::Right) {}

std::optional<avatar::TrackedHand> UpperBody::fitted(std::optional<avatar::TrackedHand> hand) const {
    if (hand) {
        hand->wrist = hand->wrist * size_;
        hand->to_elbow = hand->to_elbow * size_;
    }
    return hand;
}

void UpperBody::advance(const avatar::TrackedBody* tracked, float seconds) {
    if (tracked == nullptr) {
        posture_.advance(nullptr, seconds);
        left_hand_.advance(std::nullopt, seconds);
        right_hand_.advance(std::nullopt, seconds);
        return;
    }
    auto body = *tracked;
    body.eyes = body.eyes * size_;
    posture_.advance(&body, seconds);
    left_hand_.advance(fitted(body.left), seconds);
    right_hand_.advance(fitted(body.right), seconds);
}

void UpperBody::hold_head(Gaze& gaze) const {
    if (posture_.share() > 0.0F) {
        const auto ahead = posture_.head().turn({0.0F, 0.0F, 1.0F});
        gaze.hold_head({std::atan2(ahead.x, ahead.z), std::asin(std::clamp(ahead.y, -1.0F, 1.0F))});
    }
}

void UpperBody::bend_back(avatar::BodyPose& pose, Posture::Hips& hips) const {
    posture_.write_to(pose, hips, left_hand_, right_hand_);
    const auto sure = posture_.share() > 0.5F ? Certainty::Tracked : Certainty::Estimated;
    pose.set_certainty(BodyPart::Head, sure);
}

void UpperBody::reach(avatar::BodyPose& pose, const Posture::Hips& hips) {
    ArmReach::Chest chest{hips.place, hips.turn};
    auto last = Bone::Hips;
    for (const auto bone : {Bone::Spine, Bone::Chest, Bone::UpperChest}) {
        chest.place = chest.place + chest.turn.turn(shape_.between(last, bone));
        chest.turn = unit(chest.turn * pose.rotation(bone));
        last = bone;
    }
    const auto hold = [&](const HeldHand& hand, ArmReach& arm, BodyShape::Side side, BodyPart part, BodyPart whole) {
        pose.stretch(whole, 1.0F);
        if (hand.share() > 0.0F) {
            arm.write(chest, hand.hand(), hand.share(), pose);
            FingerBends::write(hand.hand().fingers, side, hand.share(), pose);
        }
        pose.set_certainty(part, hand.share() > 0.5F ? Certainty::Tracked : Certainty::Estimated);
    };
    hold(left_hand_, left_arm_, BodyShape::Side::Left, BodyPart::LeftHand, BodyPart::LeftArm);
    hold(right_hand_, right_arm_, BodyShape::Side::Right, BodyPart::RightHand, BodyPart::RightArm);
}

}  // namespace vw::client
