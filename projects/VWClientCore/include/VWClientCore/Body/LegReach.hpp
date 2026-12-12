#pragma once

#include <VWClientCore/Body/BodyShape.hpp>
#include <VWClientCore/Body/FootStep.hpp>
#include <VWClientCore/Movement/IGround.hpp>

namespace vw::client {

/// Bends one leg so that its foot is where it should be. Everything is in the axes of
/// the body, in metres of the body, with the ground below the hips at 0.
class LegReach {
public:
    LegReach(const BodyShape& shape, BodyShape::Side side);

    /// Where a foot has to be.
    struct Goal {
        avatar::Vector3 ankle;
        avatar::Rotation foot;
        /// Of the toes against the foot.
        float toes = 0.0F;
    };

    /// `ground` is the ground at the foot, as the body sees it: a height and how far it
    /// climbs towards x and z. `place` is where the rest pose has the middle of the foot,
    /// and `turn` where the toes point.
    [[nodiscard]] Goal goal(const FootStep::Moment& moment, const avatar::Vector3& place, float turn,
                            const GroundPoint& ground) const;

    /// How high the hip joint may be at most for the leg to reach the ankle.
    [[nodiscard]] float highest_hip(const Goal& goal, const avatar::Vector3& hip) const;

    struct Bend {
        /// Against the axes of the body.
        avatar::Rotation upper;
        avatar::Rotation lower;
    };
    /// `forward` is where the knee points.
    [[nodiscard]] Bend bend(const avatar::Vector3& hip, const avatar::Vector3& ankle,
                            const avatar::Vector3& forward) const;

private:
    avatar::Vector3 upper_;
    avatar::Vector3 lower_;
    float upper_length_;
    float lower_length_;
    float ankle_height_;
    /// From below the ankle.
    avatar::Vector3 ball_;
    avatar::Vector3 heel_;
};

}  // namespace vw::client
