#pragma once

#include <VWClientCore/Body/BodyMath.hpp>
#include <VWClientCore/Body/Gait.hpp>
#include <VWClientCore/Body/Gaze.hpp>
#include <VWShared/Avatar/BodyPose.hpp>

#include <array>
#include <cstdint>
#include <optional>

namespace vw::client {

/// Moves hips, spine, arms and head: in time with the steps, and while someone stands
/// with their breath and their weight on one leg or the other.
class Trunk {
public:
    explicit Trunk(std::uint64_t person);

    /// `phase` is that of Footwork, `leaning` how much faster someone gets, in metres a
    /// second each second.
    void advance(const Gait& gait, float phase, float leaning, float seconds);

    /// Where the hips are wanted, as a way from where they are in the rest pose.
    [[nodiscard]] avatar::Vector3 hips_shift() const { return shift_; }
    [[nodiscard]] const avatar::Rotation& hips_turn() const { return hips_; }

    void write_to(avatar::BodyPose& pose, const Gaze& gaze) const;

private:
    void carry_weight(float seconds);
    void write_spine(avatar::BodyPose& pose, const Gaze& gaze) const;
    void write_arm(avatar::BodyPose& pose, bool is_left) const;
    void bend_fingers();
    void write_fingers(avatar::BodyPose& pose) const;

    std::uint64_t person_;
    float seconds_;
    float shift_seconds_left_;
    std::uint32_t shifts_ = 0;
    /// From -1, on the right leg, to 1.
    float wanted_weight_ = 0.0F;
    float weight_ = 0.0F;
    float lean_ = 0.0F;
    Gait gait_{};
    float phase_ = 0.0F;

    avatar::Vector3 shift_;
    avatar::Rotation hips_;
    float hips_yaw_ = 0.0F;
    float hips_roll_ = 0.0F;
    float hips_pitch_ = 0.0F;
    float breath_ = 0.0F;

    /// From the thumb to the little finger of the left hand, in the order of the skeleton.
    /// Only running changes them.
    std::array<avatar::Rotation, 19> fingers_{};
    std::optional<float> fingers_for_running_;
};

}  // namespace vw::client
