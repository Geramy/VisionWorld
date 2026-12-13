#pragma once

#include <VWClientCore/Body/BodyShape.hpp>
#include <VWShared/Avatar/BodyPose.hpp>
#include <VWShared/Avatar/TrackedHand.hpp>

#include <array>

namespace vw::client {

/// Takes the angles of a TrackedHand to the bones of the fingers.
class FingerBends {
public:
    using Angles = std::array<float, avatar::TrackedHand::kFingerAngles>;

    /// `share` is how much of it counts, and the rest is what the pose had before.
    static void write(const Angles& angles, BodyShape::Side side, float share, avatar::BodyPose& pose);

    /// The three joints and the tip of each finger, from the index finger to the little one,
    /// and then of the thumb. In the axes of a left hand: along the fingers, out of its back,
    /// towards the thumb.
    using Joints = std::array<std::array<avatar::Vector3, 4>, 5>;
    /// The other way round: what bends a hand whose joints are in these places.
    [[nodiscard]] static Angles of(const Joints& joints);
};

}  // namespace vw::client
