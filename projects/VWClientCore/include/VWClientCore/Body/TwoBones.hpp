#pragma once

#include <VWClientCore/Body/BodyMath.hpp>

namespace vw::client {

/// Bends an arm or a leg so that its end is where it should be.
class TwoBones {
public:
    /// `upper` and `lower` are the ways along the bones in the rest pose, and `out` is where
    /// the knee or the elbow points there. The end comes no nearer than `shortest`.
    TwoBones(const avatar::Vector3& upper, const avatar::Vector3& lower, const avatar::Vector3& out,
             float shortest);

    struct Bend {
        /// Against the axes of the body.
        avatar::Rotation upper;
        avatar::Rotation lower;
    };
    /// `out` is where the knee or the elbow should point. With a `stretch` of 1.1 both bones
    /// are a tenth longer.
    [[nodiscard]] Bend bend(const avatar::Vector3& from, const avatar::Vector3& to,
                            const avatar::Vector3& out, float stretch = 1.0F) const;

    /// From one end to the other when it is as good as straight.
    [[nodiscard]] float longest() const;

private:
    avatar::Vector3 upper_;
    avatar::Vector3 lower_;
    avatar::Vector3 upper_side_;
    avatar::Vector3 lower_side_;
    float upper_length_;
    float lower_length_;
    float shortest_;
};

}  // namespace vw::client
