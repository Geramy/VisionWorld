#pragma once

#include <VWClientCore/Body/BodyShape.hpp>
#include <VWClientCore/Body/TwoBones.hpp>
#include <VWShared/Avatar/BodyPose.hpp>
#include <VWShared/Avatar/TrackedHand.hpp>

namespace vw::client {

/// Finds shoulder and elbow for a hand, so that the hand is exactly where it should be.
/// Works on the left arm; the right one is its mirror image.
class ArmReach {
public:
    ArmReach(const BodyShape& shape, BodyShape::Side side);

    /// Where the bone between the shoulders is.
    struct Chest {
        avatar::Vector3 place;
        avatar::Rotation turn;
    };
    /// Writes the bones from the shoulder to the hand. `share` is how much of it counts, and
    /// the rest is what the pose had before. Call it for every frame, as a forearm can be
    /// wound up in two ways and stays with the one it had.
    void write(const Chest& chest, const avatar::TrackedHand& hand, float share, avatar::BodyPose& pose);

private:
    [[nodiscard]] avatar::Rotation shoulder_for(const avatar::Vector3& way) const;
    /// Where the elbow should point. `way` goes from the shoulder to the wrist, as the chest
    /// sees it.
    [[nodiscard]] static avatar::Vector3 elbow_for(const avatar::Vector3& way);

    BodyShape::Side side_;
    avatar::Vector3 to_shoulder_;
    avatar::Vector3 to_arm_;
    TwoBones arm_;
    /// Of the hand against the forearm, around it.
    float twist_ = 0.0F;
};

}  // namespace vw::client
