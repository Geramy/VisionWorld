#include <VWClientCore/Body/BodyMath.hpp>
#include <VWClientCore/Body/JointShapes.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {

using namespace body;
using avatar::Bone;
using avatar::JointShape;

namespace {

/// How far joints are turned in the shapes, and from where on they get no more.
constexpr float kTurned = kPi / 2;
constexpr float kMost = degrees(130.0F);

float growth(float angle) {
    static const auto kWhole = 1.0F / std::cos(kTurned / 2) - 1.0F;
    return (1.0F / std::cos(std::clamp(angle, 0.0F, kMost) / 2) - 1.0F) / kWhole;
}

float height(float share) { return std::asin(std::clamp(share, -1.0F, 1.0F)); }

struct Limbs {
    Bone upper_arm;
    Bone lower_arm;
    Bone upper_leg;
    Bone lower_leg;
    /// Where the arm points at rest, along x.
    float way;
    JointShape elbow;
    JointShape arm_down;
    JointShape arm_forward;
    JointShape knee;
    JointShape seat;
    JointShape leg_back;
};

constexpr std::array kSides{
    Limbs{Bone::LeftUpperArm, Bone::LeftLowerArm, Bone::LeftUpperLeg, Bone::LeftLowerLeg, 1.0F,
          JointShape::LeftElbow, JointShape::LeftArmDown, JointShape::LeftArmForward, JointShape::LeftKnee,
          JointShape::LeftSeat, JointShape::LeftLegBack},
    Limbs{Bone::RightUpperArm, Bone::RightLowerArm, Bone::RightUpperLeg, Bone::RightLowerLeg, -1.0F,
          JointShape::RightElbow, JointShape::RightArmDown, JointShape::RightArmForward, JointShape::RightKnee,
          JointShape::RightSeat, JointShape::RightLegBack}};

}  // namespace

JointShapes::Shares JointShapes::of(const avatar::BodyPose& pose) {
    Shares shares{};
    const auto share = [&shares](JointShape shape) -> float& { return shares[static_cast<std::size_t>(shape)]; };
    for (const auto& side : kSides) {
        const auto arm = pose.rotation(side.upper_arm).turn({side.way, 0.0F, 0.0F});
        const auto fore = pose.rotation(side.lower_arm).turn({side.way, 0.0F, 0.0F});
        const auto thigh = pose.rotation(side.upper_leg).turn({0.0F, -1.0F, 0.0F});
        const auto shin = pose.rotation(side.lower_leg).turn({0.0F, -1.0F, 0.0F});
        share(side.elbow) = growth(std::atan2(std::hypot(fore.y, fore.z), fore.x * side.way));
        share(side.arm_down) = growth(height(-arm.y));
        share(side.arm_forward) = growth(height(arm.z));
        share(side.knee) = growth(std::atan2(-shin.z, -shin.y));
        // A leg that is raised to the side points neither to the front nor back.
        const auto aside = std::hypot(thigh.x, thigh.z);
        const auto forward = std::atan2(aside, -thigh.y) * thigh.z / std::max(aside, 1e-6F);
        share(side.seat) = growth(forward);
        share(side.leg_back) = growth(-forward);
    }
    const auto both = std::min(share(JointShape::LeftSeat), share(JointShape::RightSeat));
    share(JointShape::LeftSeat) -= both;
    share(JointShape::RightSeat) -= both;
    share(JointShape::BothSeat) = both;
    return shares;
}

void JointShapes::write_after_face(const avatar::BodyPose& pose, std::span<float, kWithFace> shares) {
    constexpr auto kFace = avatar::Skeleton::kFaceShapes.size();
    for (std::size_t shape = 0; shape < kFace; ++shape) {
        shares[shape] = pose.face(avatar::Skeleton::kFaceShapes.id_at(shape));
    }
    std::ranges::copy(of(pose), shares.begin() + kFace);
}

}  // namespace vw::client
