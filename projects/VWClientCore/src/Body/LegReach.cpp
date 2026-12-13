#include <VWClientCore/Body/LegReach.hpp>

namespace vw::client {

using namespace body;
using avatar::Bone;

namespace {

/// The heel is this far behind the ankle.
constexpr float kHeelMetres = 0.05F;
/// The hips come down no further than this for a foot that is far away. It leaves the ground.
constexpr float kLowestHip = 0.83F;

}  // namespace

LegReach::LegReach(const BodyShape& shape, BodyShape::Side side)
    : LegReach(shape, side == BodyShape::Side::Left
                          ? Bones{Bone::LeftUpperLeg, Bone::LeftLowerLeg, Bone::LeftFoot, Bone::LeftToes}
                          : Bones{Bone::RightUpperLeg, Bone::RightLowerLeg, Bone::RightFoot, Bone::RightToes}) {}

LegReach::LegReach(const BodyShape& shape, const Bones& bones)
    : leg_(shape.between(bones.upper, bones.lower), shape.between(bones.lower, bones.foot), {0.0F, 0.0F, 1.0F},
           std::abs(length(shape.between(bones.upper, bones.lower)) -
                    length(shape.between(bones.lower, bones.foot))) +
               0.02F),
      ankle_height_(shape.place(bones.foot).y),
      ball_(shape.between(bones.foot, bones.toes)),
      heel_{0.0F, 0.0F, -kHeelMetres} {
    ball_.y = 0.0F;
}

LegReach::Goal LegReach::goal(const FootStep::Moment& moment, const Vector3& place, float turn,
                              const GroundPoint& ground) const {
    const Vector3 up = unit(Vector3{-ground.rise_x, 1.0F, -ground.rise_z});
    const auto on_ground = turn_between({0.0F, 1.0F, 0.0F}, up) * about_y(turn);
    const auto foot = on_ground * about_x(moment.roll);
    const auto& pivot = moment.roll > 0.0F ? ball_ : heel_;
    const Vector3 sole{place.x, ground.height + moment.lift, place.z};
    const auto ankle = sole + on_ground.turn(pivot) +
                       foot.turn(Vector3{0.0F, ankle_height_, 0.0F} - pivot);
    return {.ankle = ankle, .foot = foot, .toes = -std::max(std::min(moment.toes, moment.roll), 0.0F)};
}

float LegReach::highest_hip(const Goal& goal, const Vector3& hip) const {
    const auto reach = leg_.longest();
    const auto x = goal.ankle.x - hip.x;
    const auto z = goal.ankle.z - hip.z;
    return goal.ankle.y + std::max(std::sqrt(std::max(reach * reach - x * x - z * z, 0.0F)), kLowestHip * reach);
}

LegReach::Bend LegReach::bend(const Vector3& hip, const Vector3& ankle, const Vector3& forward) const {
    return leg_.bend(hip, ankle, forward);
}

}  // namespace vw::client
