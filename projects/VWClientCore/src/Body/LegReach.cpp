#include <VWClientCore/Body/LegReach.hpp>

namespace vw::client {

using namespace body;
using avatar::Bone;

namespace {

/// The heel is this far behind the ankle.
constexpr float kHeelMetres = 0.05F;
/// A leg never gets quite straight, as the knee would snap.
constexpr float kStraightest = 0.996F;
/// The hips come down no further than this for a foot that is far away. It leaves the ground.
constexpr float kLowestHip = 0.83F;

/// The turn that takes one pair of directions at a right angle to another.
Rotation turn_frame(const Vector3& along, const Vector3& side, const Vector3& new_along,
                    const Vector3& new_side) {
    const auto first = turn_between(along, new_along);
    const auto rolled = first.turn(side);
    const auto angle = std::atan2(dot(cross(rolled, new_side), unit(new_along)), dot(rolled, new_side));
    const auto axis = unit(new_along) * std::sin(angle / 2);
    return unit(Rotation{axis.x, axis.y, axis.z, std::cos(angle / 2)} * first);
}

}  // namespace

LegReach::LegReach(const BodyShape& shape, BodyShape::Side side) {
    const bool is_left = side == BodyShape::Side::Left;
    const auto foot = is_left ? Bone::LeftFoot : Bone::RightFoot;
    const auto knee = is_left ? Bone::LeftLowerLeg : Bone::RightLowerLeg;
    upper_ = shape.between(is_left ? Bone::LeftUpperLeg : Bone::RightUpperLeg, knee);
    lower_ = shape.between(knee, foot);
    upper_length_ = length(upper_);
    lower_length_ = length(lower_);
    ankle_height_ = shape.place(foot).y;
    ball_ = shape.between(foot, is_left ? Bone::LeftToes : Bone::RightToes);
    ball_.y = 0.0F;
    heel_ = {0.0F, 0.0F, -kHeelMetres};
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
    const auto reach = (upper_length_ + lower_length_) * kStraightest;
    const auto x = goal.ankle.x - hip.x;
    const auto z = goal.ankle.z - hip.z;
    return goal.ankle.y + std::max(std::sqrt(std::max(reach * reach - x * x - z * z, 0.0F)), kLowestHip * reach);
}

LegReach::Bend LegReach::bend(const Vector3& hip, const Vector3& ankle, const Vector3& forward) const {
    const auto shortest = std::abs(upper_length_ - lower_length_) + 0.02F;
    const auto longest = (upper_length_ + lower_length_) * kStraightest;
    const auto down = unit(ankle - hip);
    const auto distance = std::clamp(length(ankle - hip), shortest, longest);
    // How far down the leg the knee is, and how far in front of it.
    const auto along = (distance * distance + upper_length_ * upper_length_ -
                        lower_length_ * lower_length_) / (2.0F * distance);
    const auto out = std::sqrt(std::max(upper_length_ * upper_length_ - along * along, 0.0F));
    const auto ahead = unit(forward - down * dot(forward, down));
    const auto knee = hip + down * along + ahead * out;

    const auto side = unit(cross(ahead, down));
    const auto side_of = [](const Vector3& bone) {
        return unit(cross(Vector3{0.0F, 0.0F, 1.0F}, bone));
    };
    return {.upper = turn_frame(upper_, side_of(upper_), knee - hip, side),
            .lower = turn_frame(lower_, side_of(lower_), hip + down * distance - knee, side)};
}

}  // namespace vw::client
