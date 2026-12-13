#include <VWClientCore/Body/BodyMotion.hpp>

#include <cmath>

namespace vw::client {

using namespace body;
using avatar::Bone;
using avatar::BodyPart;
using avatar::Certainty;

namespace {

/// Nobody walks this far in one frame, in metres of the body: they were put there.
constexpr float kJumpMetres = 1.5F;
constexpr float kSpeedSeconds = 0.10F;
constexpr float kFasterSeconds = 0.05F;
constexpr float kSlowerSeconds = 0.2F;
/// Feet this far above the ground do not touch it.
constexpr float kOffGround = 0.04F;

struct Leg {
    Bone upper, lower, foot, toes;
};
constexpr std::array kLegs{
    Leg{Bone::LeftUpperLeg, Bone::LeftLowerLeg, Bone::LeftFoot, Bone::LeftToes},
    Leg{Bone::RightUpperLeg, Bone::RightLowerLeg, Bone::RightFoot, Bone::RightToes}};

/// The ground as the body sees it.
GroundPoint seen_from(const BodyPlace& place, const GroundPoint& ground) {
    if (!ground.is_known) {
        return {};
    }
    const auto left = about_y(place.turn()).turn({1.0F, 0.0F, 0.0F});
    const auto ahead = about_y(place.turn()).turn({0.0F, 0.0F, 1.0F});
    return {.height = (ground.height - place.feet.y) / place.scale,
            .rise_x = ground.rise_x * left.x + ground.rise_z * left.z,
            .rise_z = ground.rise_x * ahead.x + ground.rise_z * ahead.z};
}

}  // namespace

BodyMotion::BodyMotion(const BodyShape& shape, std::uint64_t person)
    : shape_(shape),
      legs_{LegReach{shape, BodyShape::Side::Left}, LegReach{shape, BodyShape::Side::Right}},
      footwork_(shape, person),
      trunk_(person),
      gaze_(person),
      blinking_(person),
      upper_(shape) {
    for (std::size_t part = 0; part < avatar::Skeleton::kParts.size(); ++part) {
        pose_.set_certainty(static_cast<BodyPart>(part), Certainty::Estimated);
    }
}

void BodyMotion::take_shape(const BodyShape& shape) {
    shape_ = shape;
    legs_ = {LegReach{shape, BodyShape::Side::Left}, LegReach{shape, BodyShape::Side::Right}};
    footwork_.take_shape(shape);
}

void BodyMotion::move(const Moment& moment) {
    const auto& place = moment.place;
    const auto seconds = std::max(moment.seconds, 0.0F);
    auto way = last_feet_ ? place.feet - *last_feet_ : Vector3{};
    way.y = 0.0F;
    const bool was_put = !last_feet_ || length(way) > kJumpMetres * place.scale;
    last_feet_ = place.feet;
    if (was_put) {
        velocity_ = {};
        footwork_.stand_at(place);
    } else if (seconds > 0.0F) {
        velocity_ = mix(velocity_, way * (1.0F / seconds), share_of_way(seconds, kSpeedSeconds));
    }
    const auto speed = length(velocity_) / place.scale;
    const auto leaning = seconds > 0.0F ? (speed - speed_) / seconds : 0.0F;
    speed_ = speed;
    // Nobody changes from running to standing within a single step.
    const auto time = speed > pace_ ? kFasterSeconds : kSlowerSeconds;
    pace_ = was_put ? speed : std::lerp(pace_, speed, share_of_way(seconds, time));
    const auto along = length(velocity_);
    const auto ahead = along > 0.0F ? dot(velocity_, about_y(place.turn()).turn({0.0F, 0.0F, 1.0F})) / along : 1.0F;
    ahead_ = std::lerp(ahead_, ahead, share_of_way(seconds, kSlowerSeconds));
    gait_ = Gait::at(pace_, ahead_);

    const bool is_up = moment.metres_up > kOffGround * place.scale;
    in_air_ += ((is_up ? 1.0F : 0.0F) - in_air_) * share_of_way(seconds, is_up ? 0.06F : 0.04F);
    if (is_up) {
        footwork_.stand_at(place);
    } else {
        footwork_.advance(place, velocity_, gait_, seconds);
    }
    trunk_.advance(gait_, footwork_.phase(), leaning, seconds);

    std::optional<Vector3> somebody;
    if (moment.somebody) {
        somebody = place.to_body(*moment.somebody) - shape_.place(Bone::LeftEye);
        somebody->x += shape_.place(Bone::LeftEye).x;
    }
    upper_.advance(moment.tracked, seconds);
    upper_.hold_head(gaze_);
    if (moment.looks_ahead) {
        gaze_.look_ahead();
    }
    gaze_.advance(somebody, gait_.effort, seconds);
    if (gaze_.has_jumped()) {
        blinking_.blink_soon();
    }
    blinking_.advance(seconds);

    trunk_.write_to(pose_, gaze_);
    hips_ = {shape_.place(Bone::Hips) + trunk_.hips_shift(), trunk_.hips_turn()};
    upper_.bend_back(pose_, hips_);
    gaze_.write_eyes_to(pose_);
    blinking_.write_to(pose_);
}

LegReach::Goal BodyMotion::hanging(std::size_t leg) const {
    const auto& foot = shape_.place(kLegs[leg].foot);
    const auto ahead = leg == 0 ? 0.10F : -0.06F;
    return {.ankle = foot + Vector3{0.0F, 0.07F, ahead}, .foot = about_x(degrees(28.0F)), .toes = 0.0F};
}

void BodyMotion::bend_legs(const Moment& moment, const Footwork::Feet& feet,
                           const std::array<GroundPoint, 2>& ground) {
    const auto& place = moment.place;
    auto hips = hips_.place;
    std::array<LegReach::Goal, 2> goals;
    std::array<float, 2> turns{};
    auto lowest = 0.0F;
    for (std::size_t leg = 0; leg < legs_.size(); ++leg) {
        auto at = place.to_body(feet[leg].print.place);
        turns[leg] = shortest_turn(place.turn(), feet[leg].print.turn);
        goals[leg] = legs_[leg].goal(feet[leg], at, turns[leg], seen_from(place, ground[leg]));
        const auto loose = hanging(leg);
        goals[leg].ankle = mix(goals[leg].ankle, loose.ankle, in_air_);
        goals[leg].foot = mix(goals[leg].foot, loose.foot, in_air_);

        const auto joint = hips_.turn.turn(shape_.between(Bone::Hips, kLegs[leg].upper));
        const auto highest = legs_[leg].highest_hip(goals[leg], hips + joint) - joint.y;
        // A foot that is about to come down begins to count early, so that nothing jerks.
        const auto free = (1.0F - feet[leg].load) * 0.2F + in_air_;
        lowest = std::min(lowest, highest + free - hips.y);
    }
    hips_up_ = std::min(hips_up_ + (lowest - hips_up_) * share_of_way(moment.seconds, 0.05F), lowest);
    hips.y += hips_up_;

    pose_.place_hips(hips * (1.0F / shape_.leg_length()));
    pose_.turn(Bone::Hips, hips_.turn);
    for (std::size_t leg = 0; leg < legs_.size(); ++leg) {
        write_leg(leg, hips, goals[leg], turns[leg]);
    }
    upper_.reach(pose_, {hips, hips_.turn});
}

void BodyMotion::write_leg(std::size_t leg, const Vector3& hips, const LegReach::Goal& goal, float turn) {
    const auto& bones = kLegs[leg];
    const auto joint = hips + hips_.turn.turn(shape_.between(Bone::Hips, bones.upper));
    // The knee points between where the hips and where the toes point.
    const auto knee = about_y(turn * 0.6F).turn({0.0F, 0.0F, 1.0F});
    const auto bend = legs_[leg].bend(joint, goal.ankle, knee);
    pose_.turn(bones.upper, unit(hips_.turn.inverse() * bend.upper));
    pose_.turn(bones.lower, unit(bend.upper.inverse() * bend.lower));
    pose_.turn(bones.foot, unit(bend.lower.inverse() * goal.foot));
    pose_.turn(bones.toes, about_x(goal.toes));
}

}  // namespace vw::client
