#pragma once

#include <VWShared/Avatar/Certainty.hpp>
#include <VWShared/Avatar/Rotation.hpp>
#include <VWShared/Avatar/Skeleton.hpp>

#include <algorithm>
#include <array>

namespace vw::avatar {

/// What a body does in one moment, without saying how it was found out and without
/// anything about the body's own size, so it fits everybody.
class BodyPose {
public:
    /// How the bone is turned against its parent, compared with the rest pose. Both are
    /// measured in the axes of the body and not in those of a file's bones, so in the
    /// rest pose nothing is turned.
    [[nodiscard]] const Rotation& rotation(Bone bone) const { return rotations_[index(bone)]; }
    void turn(Bone bone, const Rotation& rotation) { rotations_[index(bone)] = rotation; }

    /// From the ground below the person to the hips, in leg lengths: how high the hips of
    /// that body are when it stands. {0, 1, 0} is standing.
    [[nodiscard]] const Vector3& hips() const { return hips_; }
    void place_hips(const Vector3& leg_lengths) { hips_ = leg_lengths; }

    /// How much longer than its own the bones of an arm are, as the hand has to be where
    /// the wearer's hand is. 1 for all parts but the arms.
    [[nodiscard]] float stretch(BodyPart part) const { return stretches_[index(part)]; }
    void stretch(BodyPart arm, float factor) { stretches_[index(arm)] = factor; }

    /// From 0 to 1.
    [[nodiscard]] float face(FaceShape shape) const { return face_[index(shape)]; }
    /// Also takes numbers that are out of range or not numbers at all.
    void set_face(FaceShape shape, float amount) {
        face_[index(shape)] = amount > 0.0F ? std::min(amount, 1.0F) : 0.0F;
    }

    [[nodiscard]] Certainty certainty(BodyPart part) const { return certainties_[index(part)]; }
    void set_certainty(BodyPart part, Certainty certainty) {
        certainties_[index(part)] = certainty;
    }

    friend bool operator==(const BodyPose&, const BodyPose&) = default;

private:
    template <typename Id>
    static constexpr std::size_t index(Id id) {
        return static_cast<std::size_t>(id);
    }
    static constexpr std::array<float, Skeleton::kParts.size()> unstretched() {
        std::array<float, Skeleton::kParts.size()> ones{};
        ones.fill(1.0F);
        return ones;
    }

    Vector3 hips_{0.0F, 1.0F, 0.0F};
    std::array<Rotation, Skeleton::kBones.size()> rotations_{};
    std::array<float, Skeleton::kFaceShapes.size()> face_{};
    std::array<Certainty, Skeleton::kParts.size()> certainties_{};
    std::array<float, Skeleton::kParts.size()> stretches_ = unstretched();
};

}  // namespace vw::avatar
