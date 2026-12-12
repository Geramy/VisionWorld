#pragma once

#include <VWShared/Avatar/BodyPose.hpp>

#include <array>

namespace vw::client {

/// How much of each joint shape a pose needs. A body shrinks where it bends, as its points
/// hang on two bones at once. The shapes give it back its form. They are worked out by
/// tools/avatar/packing/joints.py, which has the same sums: change both together.
class JointShapes {
public:
    using Shares = std::array<float, avatar::Skeleton::kJointShapes.size()>;

    /// In the order of avatar::JointShape. From 0, and about 3 for a knee that is bent all
    /// the way.
    [[nodiscard]] static Shares of(const avatar::BodyPose& pose);
};

}  // namespace vw::client
