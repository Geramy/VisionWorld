#include <VWClientCore/Body/FingerBends.hpp>

#include <VWClientCore/Body/BodyMath.hpp>

namespace vw::client {

using namespace body;
using avatar::Bone;
using avatar::TrackedHand;

namespace {

/// The first joint of each finger and of the thumb. The others follow in the skeleton.
constexpr std::array kLeft{Bone::LeftIndexProximal, Bone::LeftMiddleProximal, Bone::LeftRingProximal,
                           Bone::LeftLittleProximal, Bone::LeftThumbMetacarpal};
constexpr std::array kRight{Bone::RightIndexProximal, Bone::RightMiddleProximal, Bone::RightRingProximal,
                            Bone::RightLittleProximal, Bone::RightThumbMetacarpal};
constexpr std::size_t kThumb = 4;
constexpr std::size_t kJointsOfAFinger = 3;

/// No joint of a hand goes further than this either way.
constexpr float kMostBend = degrees(125.0F);
constexpr float kMostBack = degrees(50.0F);
constexpr float kMostSpread = degrees(70.0F);

struct Joint {
    float bend = 0.0F;
    float spread = 0.0F;
};

/// For a finger along x whose palm is below.
Rotation turn_of(const Joint& joint) {
    return about_y(-std::clamp(joint.spread, -kMostSpread, kMostSpread)) *
           about_z(-std::clamp(joint.bend, -kMostBack, kMostBend));
}

Joint joint_towards(const Vector3& way) {
    const auto flat = std::hypot(way.x, way.z);
    // A finger that points straight down spreads nowhere.
    const auto sure = smooth(0.15F, 0.5F, flat / std::max(length(way), 1e-6F));
    const auto ahead = way.x >= 0.0F ? flat : -flat;
    const auto spread = way.x >= 0.0F ? std::atan2(way.z, way.x) : std::atan2(-way.z, -way.x);
    return {std::atan2(-way.y, ahead), spread * sure};
}

std::size_t first_angle(std::size_t finger, std::size_t joint) {
    return finger == kThumb ? TrackedHand::kThumb + 2 * joint : 4 * finger + (joint == 0 ? 0 : joint + 1);
}

Joint joint_of(const FingerBends::Angles& angles, std::size_t finger, std::size_t joint) {
    const auto at = first_angle(finger, joint);
    const bool spreads = finger == kThumb || joint == 0;
    return {angles[at], spreads ? angles[at + 1] : 0.0F};
}

/// The thumb points between along and towards itself. This takes it to where a finger is.
Rotation to_finger(std::size_t finger) {
    return about_y(finger == kThumb ? degrees(45.0F) : 0.0F);
}

}  // namespace

void FingerBends::write(const Angles& angles, BodyShape::Side side, float share, avatar::BodyPose& pose) {
    const bool is_left = side == BodyShape::Side::Left;
    for (std::size_t finger = 0; finger < kLeft.size(); ++finger) {
        const auto across = to_finger(finger);
        for (std::size_t joint = 0; joint < kJointsOfAFinger; ++joint) {
            const auto first = static_cast<std::size_t>(is_left ? kLeft[finger] : kRight[finger]);
            const auto bone = static_cast<Bone>(first + joint);
            const auto turn = across.inverse() * turn_of(joint_of(angles, finger, joint)) * across;
            pose.turn(bone, mix(pose.rotation(bone), is_left ? turn : mirrored(turn), share));
        }
    }
}

FingerBends::Angles FingerBends::of(const Joints& joints) {
    Angles angles{};
    for (std::size_t finger = 0; finger < joints.size(); ++finger) {
        auto from_hand = to_finger(finger);
        for (std::size_t joint = 0; joint < kJointsOfAFinger; ++joint) {
            const auto found = joint_towards(from_hand.turn(joints[finger][joint + 1] - joints[finger][joint]));
            const auto at = first_angle(finger, joint);
            angles[at] = found.bend;
            if (finger == kThumb || joint == 0) {
                angles[at + 1] = found.spread;
            }
            from_hand = turn_of(joint_of(angles, finger, joint)).inverse() * from_hand;
        }
    }
    return angles;
}

}  // namespace vw::client
