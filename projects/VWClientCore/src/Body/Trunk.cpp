#include <VWClientCore/Body/Trunk.hpp>

#include <array>
#include <cmath>

namespace vw::client {

using namespace body;
using avatar::Bone;

namespace {

/// Breaths a second, at rest and while running.
constexpr float kCalmBreath = 0.23F;
constexpr float kFastBreath = 0.55F;

/// Slow and never quite the same, from -1 to 1.
float drift(float seconds, float offset) {
    return 0.6F * std::sin(seconds * 0.43F + offset * 17.0F) +
           0.4F * std::sin(seconds * 0.97F + offset * 41.0F);
}

}  // namespace

Trunk::Trunk(std::uint64_t person)
    : person_(person),
      seconds_(200.0F * trait(person, 1)),
      shift_seconds_left_(8.0F * trait(person, 2)) {}

void Trunk::carry_weight(float seconds) {
    shift_seconds_left_ -= seconds;
    if (shift_seconds_left_ <= 0.0F) {
        ++shifts_;
        const auto chance = trait(person_, 1000 + 2 * shifts_);
        shift_seconds_left_ = 4.0F + 9.0F * trait(person_, 1001 + 2 * shifts_);
        const auto side = wanted_weight_ > 0.0F ? -1.0F : 1.0F;
        wanted_weight_ = chance < 0.25F ? 0.0F : side * (0.5F + 0.5F * chance);
    }
    weight_ += (wanted_weight_ - weight_) * share_of_way(seconds, 0.55F);
}

void Trunk::advance(const Gait& gait, float phase, float leaning, float seconds) {
    gait_ = gait;
    phase_ = phase;
    seconds_ += seconds;
    carry_weight(seconds);
    lean_ += (std::clamp(leaning * degrees(2.2F), -degrees(7.0F), degrees(9.0F)) - lean_) *
             share_of_way(seconds, 0.2F);

    const auto walking = gait.effort * (1.0F - gait.running);
    const auto still = 1.0F - gait.effort;
    // The moment at which the left leg carries everything.
    const auto on_left = kFullTurn * (phase - gait.ground_share / 2);
    const auto landing = std::cos(kFullTurn * phase);

    const auto bounce = std::cos(2.0F * on_left);
    shift_.x = gait.effort * std::lerp(0.020F, 0.008F, gait.running) * std::cos(on_left) +
               still * (0.034F * weight_ + 0.004F * drift(seconds_, 0.3F));
    shift_.y = -0.003F - 0.004F * still * std::abs(weight_) - 0.008F * walking -
               0.052F * gait.running + 0.016F * walking * bounce - 0.034F * gait.running * bounce;
    shift_.z = still * 0.004F * drift(seconds_, 0.7F);

    hips_yaw_ = -gait.effort * degrees(std::lerp(5.0F, 8.0F, gait.running)) * landing +
                still * degrees(2.0F) * weight_;
    hips_roll_ = gait.effort * degrees(2.6F) * std::cos(on_left) + still * degrees(2.4F) * weight_;
    hips_pitch_ = walking * degrees(2.0F) + gait.running * degrees(7.0F) + lean_;
    hips_ = about_y(hips_yaw_) * about_z(hips_roll_) * about_x(hips_pitch_);
}

void Trunk::write_to(avatar::BodyPose& pose, const Gaze& gaze) const {
    write_spine(pose, gaze);
    write_arm(pose, true);
    write_arm(pose, false);
    write_fingers(pose);
}

void Trunk::write_spine(avatar::BodyPose& pose, const Gaze& gaze) const {
    const auto still = 1.0F - gait_.effort;
    const auto breath = std::sin(kFullTurn * seconds_ * std::lerp(kCalmBreath, kFastBreath, gait_.running));
    const auto landing = std::cos(kFullTurn * phase_);
    // The chest turns against the hips, as the arms do.
    const auto chest_yaw = gait_.effort * degrees(std::lerp(4.5F, 9.0F, gait_.running)) * landing +
                           still * (gaze.head().yaw * 0.12F + degrees(1.2F) * drift(seconds_, 0.1F));
    const auto yaw = (chest_yaw - hips_yaw_) / 3;
    const auto roll = -(hips_roll_ * 1.15F + still * degrees(0.8F) * drift(seconds_, 0.5F)) / 3;
    const auto pitch = -hips_pitch_ * 0.35F / 3;
    const auto bend = about_y(yaw) * about_z(roll) * about_x(pitch);
    pose.turn(Bone::Spine, bend);
    pose.turn(Bone::Chest, bend * about_x(-degrees(0.5F) * breath));
    pose.turn(Bone::UpperChest, bend * about_x(-degrees(0.9F) * breath));

    // Head and neck together end up where the gaze wants them, however the body sways.
    const auto chest = hips_ * pose.rotation(Bone::Spine) * pose.rotation(Bone::Chest) *
                       pose.rotation(Bone::UpperChest);
    const auto tilt = still * degrees(1.8F) * drift(seconds_ * 0.7F, 0.9F);
    const auto nod = gait_.running * degrees(4.0F) + degrees(0.8F) * still * drift(seconds_, 0.2F);
    const auto wanted = about_y(gaze.head().yaw) * about_x(nod - gaze.head().pitch) * about_z(tilt);
    const auto all = unit(chest.inverse() * wanted);
    const Rotation none{};
    const auto sign = all.w < 0.0F ? -1.0F : 1.0F;
    const auto neck = unit(Rotation{std::lerp(none.x, all.x * sign, 0.45F), std::lerp(none.y, all.y * sign, 0.45F),
                                    std::lerp(none.z, all.z * sign, 0.45F), std::lerp(none.w, all.w * sign, 0.45F)});
    pose.turn(Bone::Neck, neck);
    pose.turn(Bone::Head, unit(neck.inverse() * all));
}

void Trunk::write_arm(avatar::BodyPose& pose, bool is_left) const {
    const auto side = is_left ? 1.0F : -1.0F;
    const auto still = 1.0F - gait_.effort;
    const auto offset = is_left ? 0.15F : 0.65F;
    // Each arm goes forwards with the leg of the other side, a little later.
    const auto swing = -side * std::cos(kFullTurn * (phase_ - 0.03F));
    const auto reach = gait_.effort * degrees(std::lerp(17.0F, 34.0F, gait_.running));
    const auto habit = trait(person_, is_left ? 20 : 21);
    const auto forwards = reach * swing - gait_.running * degrees(12.0F) + degrees(3.0F) +
                          still * degrees(1.6F) * drift(seconds_, offset);
    const auto hanging = degrees(std::lerp(75.0F + 3.0F * habit, 70.0F, gait_.running)) -
                         still * degrees(0.8F) * drift(seconds_, offset + 0.2F);
    const auto breath = std::sin(kFullTurn * seconds_ * std::lerp(kCalmBreath, kFastBreath, gait_.running));
    const auto shoulder = about_y(-side * reach * swing * 0.15F) *
                          about_z(side * (degrees(0.7F) * breath - degrees(4.0F)));
    const auto upper = about_x(-forwards) * about_z(-side * hanging) * about_x(degrees(8.0F));
    const auto elbow = std::lerp(degrees(9.0F + 8.0F * habit) + gait_.effort * degrees(9.0F + 9.0F * swing),
                                 degrees(88.0F + 12.0F * swing), gait_.running);
    const auto twist = degrees(std::lerp(34.0F, 12.0F, gait_.running));

    pose.turn(is_left ? Bone::LeftShoulder : Bone::RightShoulder, shoulder);
    pose.turn(is_left ? Bone::LeftUpperArm : Bone::RightUpperArm, upper);
    pose.turn(is_left ? Bone::LeftLowerArm : Bone::RightLowerArm, about_y(-side * elbow));
    pose.turn(is_left ? Bone::LeftLowerArmTwist : Bone::RightLowerArmTwist, about_x(twist * 0.5F));
    pose.turn(is_left ? Bone::LeftHand : Bone::RightHand,
              about_x(twist) * about_z(-side * degrees(4.0F)) * about_y(side * degrees(3.0F)));
}

void Trunk::write_fingers(avatar::BodyPose& pose) const {
    constexpr std::array kLeft{Bone::LeftIndexProximal, Bone::LeftMiddleProximal, Bone::LeftRingProximal,
                               Bone::LeftLittleProximal};
    constexpr std::array kRight{Bone::RightIndexProximal, Bone::RightMiddleProximal, Bone::RightRingProximal,
                                Bone::RightLittleProximal};
    constexpr std::array kShares{1.0F, 1.5F, 0.8F};
    const auto loose = 0.8F + 0.5F * trait(person_, 30) + 1.0F * gait_.running;
    for (std::size_t finger = 0; finger < kLeft.size(); ++finger) {
        const auto bend = degrees(19.0F + 4.0F * static_cast<float>(finger)) * loose;
        for (std::size_t joint = 0; joint < kShares.size(); ++joint) {
            // The joints of a finger follow one another in the skeleton.
            const auto next = [joint](Bone bone) {
                return static_cast<Bone>(static_cast<std::size_t>(bone) + joint);
            };
            pose.turn(next(kLeft[finger]), about_z(-bend * kShares[joint]));
            pose.turn(next(kRight[finger]), about_z(bend * kShares[joint]));
        }
    }
    // The thumb lies beside the fingers, a little below the palm.
    const auto tuck = degrees(22.0F + 10.0F * gait_.running);
    pose.turn(Bone::LeftThumbMetacarpal, about_y(tuck) * about_z(-tuck));
    pose.turn(Bone::RightThumbMetacarpal, about_y(-tuck) * about_z(tuck));
    for (const auto joint : {Bone::LeftThumbProximal, Bone::LeftThumbDistal}) {
        pose.turn(joint, about_y(degrees(14.0F)));
    }
    for (const auto joint : {Bone::RightThumbProximal, Bone::RightThumbDistal}) {
        pose.turn(joint, about_y(-degrees(14.0F)));
    }
}

}  // namespace vw::client
