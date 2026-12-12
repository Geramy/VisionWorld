#pragma once

namespace vw::client {

/// How someone walks or runs at one speed. All lengths are for a life-size person.
struct Gait {
    /// Slower than this, people stand and only shift their feet.
    static constexpr float kStandingSpeed = 0.12F;

    /// `ahead` is 1 for someone who goes where they look, and -1 for someone who goes backwards.
    static Gait at(float metres_per_second, float ahead = 1.0F);

    /// From 0, standing, to 1.
    float effort;
    /// From 0, walking, to 1.
    float running;
    /// The way that two steps make.
    float cycle_metres;
    /// The part of that in which a foot is on the ground.
    float ground_share;
    /// How far in front of the hips a foot comes down.
    float lead_metres;
    /// How high a foot is lifted.
    float lift_metres;
    /// How far the foot rolls: toes up as it comes down, heel up as it leaves.
    float heel_strike;
    float toe_off;
};

}  // namespace vw::client
