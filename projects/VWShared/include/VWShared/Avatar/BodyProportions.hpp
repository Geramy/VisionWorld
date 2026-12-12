#pragma once

#include <VWShared/Avatar/AvatarLook.hpp>

#include <array>

namespace vw::avatar {

/// Where the bones of a body are in the rest pose, after its sliders. A giant has the
/// proportions of a person: multiply everything by the avatar's scale.
class BodyProportions {
public:
    explicit BodyProportions(const AvatarLook& look);

    /// How many times longer than on the standard body.
    [[nodiscard]] float length(BoneLength length) const {
        return lengths_[static_cast<std::size_t>(length)];
    }

    /// Metres from the ground between the feet.
    [[nodiscard]] const Vector3& position(Bone bone) const {
        return positions_[static_cast<std::size_t>(bone)];
    }
    /// Without what the skin adds: see PointRecord::follows_skin.
    [[nodiscard]] Vector3 position(BodyPoint point) const;

    [[nodiscard]] float eye_height() const { return position(Bone::LeftEye).y; }
    /// What BodyPose::hips() counts in.
    [[nodiscard]] float leg_length() const { return position(Bone::Hips).y; }
    [[nodiscard]] float height() const { return position(BodyPoint::HeadTop).y; }

private:
    std::array<float, tables::kLengthCount> lengths_;
    std::array<Vector3, Skeleton::kBones.size()> positions_{};
};

}  // namespace vw::avatar
