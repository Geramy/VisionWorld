#pragma once

#include <VWShared/Avatar/BodyPose.hpp>

#include <array>
#include <span>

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

    static constexpr std::size_t kWithFace = avatar::Skeleton::kFaceShapes.size() + std::tuple_size_v<Shares>;
    /// Those of the face and then these, as files count them.
    static void write_after_face(const avatar::BodyPose& pose, std::span<float, kWithFace> shares);
};

}  // namespace vw::client
